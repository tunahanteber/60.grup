#include "logger.h"

static void prefix(FILE *out, double ms, const Activity *a, char name)
{
    fprintf(out, "[%10.3f ms] %c%d %c ", ms, a->config->kind, a->config->id, name);
}

void logger_event(FILE *out, double ms, const Activity *a,
                  BufferEvent event, char name, int value)
{
    if (!out)
        return;
    prefix(out, ms, a, name);
    switch (event) {
    case BUF_CONTENDED: fputs("kilit için bekliyor", out); break;
    case BUF_LOCKED: fputs("kilidini aldı", out); break;
    case BUF_RELEASE: fputs("kilidini bıraktı", out); break;
    case BUF_WAIT_FULL: fputs("dolu, yer bekliyor", out); break;
    case BUF_WAIT_EMPTY: fputs("boş, veri bekliyor", out); break;
    case BUF_RESUMED: fputs("koşul beklemesi bitti", out); break;
    case BUF_PUT: fprintf(out, "üretti %d", value); break;
    case BUF_TAKE: fprintf(out, "tüketti %d", value); break;
    }
    fputc('\n', out);
}

void logger_timeout(FILE *out, double ms, const Activity *a, char name)
{
    if (out) {
        prefix(out, ms, a, name);
        fputs("kilit isteği zaman aşımına uğradı\n", out);
    }
}

// Yalnız doğrulanmış kapalı bir yolu yazdır. Her okta istenen tamponu göster.
void logger_cycle(FILE *out, double ms, const Activity *start)
{
    const Activity *a = start;
    fprintf(out, "[%10.3f ms] KİLİTLENME: ", ms);
    do {
        fprintf(out, "%c%d -> %c -> ", a->config->kind, a->config->id, a->resource);
        a = a->monitor->owner[a->resource - 'A'];
    } while (a != start);
    fprintf(out, "%c%d\n", a->config->kind, a->config->id);
    fflush(out);
}
