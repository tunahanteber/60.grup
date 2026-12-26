#include "metrics.h"
#include <errno.h>
#include <inttypes.h>

int metrics_report(FILE *out, const Monitor *m, const Worker *workers,
                   double seconds, double cpu_seconds)
{
    if (!out || !m || !workers || !(seconds > 0))
        return EINVAL;
    uint64_t produced = 0, taken = 0, final = 0, routed = 0;
    uint64_t waits = 0, contentions = 0, full = 0, empty = 0;
    double blocked = 0, mutex_ms = 0;
    fprintf(out, "Ölçülen süre (sn): %.6f\n", seconds);
    fputs("Çalışan  Üretim  Alınan  Biten  Kilit  Dolu  Boş  Bloke(ms)  Kilit(ms)\n", out);
    for (size_t i = 0; i < m->count; ++i) {
        const Activity *a = &m->activity[i];
        const Worker *w = &workers[i];
        const WorkerConfig *cfg = a->config;
        // Bir aktarım ikinci bir giriş öğesi değildir. Yeni üretimi
        // ve tüketicilerin hedefe yazdıklarını ayrı ayrı sayıyoruz.
        if (cfg->kind == 'P')
            produced += w->produced;
        else if (cfg->output)
            routed += w->completed;
        else
            final += w->completed;
        taken += w->consumed;
        waits += a->waits;
        contentions += a->contentions;
        full += a->full;
        empty += a->empty;
        blocked += a->blocked_ms;
        mutex_ms += a->mutex_ms;
        fprintf(out, "%c%-6d %7" PRIu64 " %7" PRIu64 " %6" PRIu64
                " %6" PRIu64 " %5" PRIu64 " %5" PRIu64 " %10.3f %10.3f\n",
                cfg->kind, cfg->id, w->produced, w->consumed, w->completed,
                a->contentions, a->full, a->empty, a->blocked_ms, a->mutex_ms);
    }
    fprintf(out, "Yeni üretim: %" PRIu64 "\nTampondan alınan: %" PRIu64
            "\nAktarım: %" PRIu64 "\nNihai tüketim: %" PRIu64
            "\nTamamlanan: %" PRIu64 "\n", produced, taken, routed, final, routed + final);
    fprintf(out, "Verim (iş/sn): %.3f\nNihai tüketim (öğe/sn): %.3f\n",
            (routed + final) / seconds, final / seconds);
    fprintf(out, "Kilit çekişmesi: %" PRIu64 "\nDolu bekleme: %" PRIu64
            "\nBoş bekleme: %" PRIu64 "\nBekleme sayısı: %" PRIu64 "\n",
            contentions, full, empty, waits);
    fprintf(out, "Toplam bloke (ms): %.3f\nToplam kilit bekleme (ms): %.3f\n",
            blocked, mutex_ms);
    // Çalışan ortalamalarının ortalaması, sık bekleyenleri düşük ağırlıklandırır.
    if (waits)
        fprintf(out, "Ortalama bekleme (ms): %.6f\n", blocked / waits);
    else
        fputs("Ortalama bekleme (ms): bekleme yok\n", out);
    fprintf(out, "Kilitlenme sayısı: %" PRIu64 "\nKilitlenme (olay/dk): %.3f\n",
            m->cycles, 60.0 * m->cycles / seconds);
    if (cpu_seconds >= 0)
        fprintf(out, "CPU (%%, bir çekirdek 100): %.3f\n", 100.0 * cpu_seconds / seconds);
    return ferror(out) ? EIO : 0;
}
