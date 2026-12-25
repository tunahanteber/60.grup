#include "config.h"
#include "common/utils.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool buffer_name(const char *s)
{
    return s[0] >= 'A' && s[0] <= 'Z' && !s[1];
}

// Bağlantı ve süre farklı satırlardan gelebilir. Aynı kimlik için tek kayıt tut.
static WorkerConfig *worker_for(Config *cfg, char kind, int id)
{
    for (size_t i = 0; i < cfg->worker_count; ++i) {
        WorkerConfig *w = &cfg->workers[i];
        if (w->kind == kind && w->id == id)
            return w;
    }

    if (cfg->worker_count >= SIZE_MAX / sizeof(WorkerConfig))
        return NULL;
    WorkerConfig *list = realloc(cfg->workers,
                                 (cfg->worker_count + 1) * sizeof *list);
    if (!list)
        return NULL;

    cfg->workers = list;
    WorkerConfig *w = &list[cfg->worker_count++];
    *w = (WorkerConfig){.kind = kind, .id = id};
    return w;
}

// A[22] gibi kapasite tanımlarında kapanıştan sonra metin kalmamalı.
static const char *parse_buffer(Config *cfg, char *name, char *size)
{
    char *tail = split_once(size, ']');
    int value;
    if (!buffer_name(name) || !tail || *tail || !positive_int(trim(size), &value))
        return "Tampon tanımı geçersiz. Örnek A[22].";

    int *capacity = &cfg->capacity[*name - 'A'];
    if (*capacity)
        return "Aynı tampon iki kez tanımlanmış.";
    *capacity = value;
    return NULL;
}

static const char *parse_time(Config *cfg, char *name, char *time, size_t line)
{
    int value, id;
    if (!positive_int(time, &value))
        return "Süre pozitif tamsayı olmalı.";
    if (strcmp(name, "t") == 0) {
        if (cfg->duration_s)
            return "Toplam çalışma süresi iki kez yazılmış.";
        cfg->duration_s = value;
        return NULL;
    }

    if ((*name != 'P' && *name != 'C') || !positive_int(name + 1, &id))
        return "İş parçacığı kimliği geçersiz.";
    WorkerConfig *w = worker_for(cfg, *name, id);
    if (!w)
        return "Bellek ayrılamadı.";
    if (w->time_line)
        return "Aynı çalışana iki süre verilmiş.";
    w->delay_ms = value;
    w->time_line = line;
    return NULL;
}

static const char *parse_route(Config *cfg, char *left, char *right, size_t line)
{
    int id;
    char input = 0, output = 0, kind;
    if (buffer_name(left)) {
        // A>C1 ve B>C3>A biçimlerinde ikinci tampon isteğe bağlıdır.
        kind = 'C';
        input = *left;
        char *target = split_once(right, '>');
        char *name = trim(right);
        if (*name != 'C' || !positive_int(name + 1, &id))
            return "Tüketici kimliği geçersiz.";
        if (target) {
            if (!buffer_name(target))
                return "Aktarım hedefi geçersiz.";
            output = *target;
        }
    } else {
        // P1>A biçiminde üreticinin yalnızca çıkış tamponu vardır.
        kind = 'P';
        if (*left != 'P' || !positive_int(left + 1, &id) || !buffer_name(right))
            return "Üretici bağlantısı geçersiz.";
        output = *right;
    }

    WorkerConfig *w = worker_for(cfg, kind, id);
    if (!w)
        return "Bellek ayrılamadı.";
    if (w->route_line)
        return "Aynı çalışana iki bağlantı verilmiş.";
    w->input = input;
    w->output = output;
    w->route_line = line;
    return NULL;
}

static const char *parse_line(Config *cfg, char *text, size_t line)
{
    char *comment = strstr(text, "//");
    if (comment)
        *comment = '\0';
    char *left = trim(text);
    if (!*left)
        return NULL;

    char *right = split_once(left, '[');
    if (right)
        return parse_buffer(cfg, trim(left), right);
    right = split_once(left, ':');
    if (right)
        return parse_time(cfg, trim(left), right, line);
    right = split_once(left, '>');
    if (right)
        return parse_route(cfg, trim(left), right, line);
    return "Bilinmeyen satır biçimi.";
}

// Tamponlar boş başlar. Önce üreticilerin yazdığı tamponları işaretle.
// Sonra erişilebilir her aktarımın hedefini ekle. En fazla 26 tampon
// işaretlenebilir. Böylece döngülü bağlantılarda da tarama sona erer.
static void warn_flow(const Config *cfg)
{
    bool reachable[BUFFER_COUNT] = {false};
    bool has_reader[BUFFER_COUNT] = {false};
    for (size_t i = 0; i < cfg->worker_count; ++i) {
        const WorkerConfig *w = &cfg->workers[i];
        if (w->kind == 'P')
            reachable[w->output - 'A'] = true;
        else
            has_reader[w->input - 'A'] = true;
    }

    bool changed;
    do {
        changed = false;
        for (size_t i = 0; i < cfg->worker_count; ++i) {
            const WorkerConfig *w = &cfg->workers[i];
            if (w->input && w->output && reachable[w->input - 'A'] &&
                !reachable[w->output - 'A']) {
                reachable[w->output - 'A'] = true;
                changed = true;
            }
        }
    } while (changed);

    // Test amacıyla dolu veya boş bırakılan tamponlara da izin ver.
    // Bu denetim yalnızca bağlantıları inceler, mutex kilitlenmesi bildirmez.
    for (int i = 0; i < BUFFER_COUNT; ++i) {
        if (has_reader[i] && !reachable[i])
            fprintf(stderr, "Uyarı: %c tamponuna üreticiden veri yolu yok. "
                    "Bu tampondan okuyanlar veri alamaz.\n", 'A' + i);
        if (reachable[i] && !has_reader[i])
            fprintf(stderr, "Uyarı: %c tamponunu okuyan tüketici yok. "
                    "Tampon dolarsa yazanlar bekler.\n", 'A' + i);
    }
}

// Tüm tanımları okuduktan sonra denetle. Böylece satır sırası sonucu değiştirmez.
static bool validate(const Config *cfg)
{
    if (!cfg->duration_s) {
        fprintf(stderr, "Toplam süre eksik (t).\n");
        return false;
    }
    for (size_t i = 0; i < cfg->worker_count; ++i) {
        const WorkerConfig *w = &cfg->workers[i];
        if (!w->route_line || !w->time_line) {
            fprintf(stderr, "Satır %zu: %c%d için %s eksik.\n",
                    w->route_line ? w->route_line : w->time_line, w->kind, w->id,
                    w->route_line ? "süre" : "bağlantı");
            return false;
        }
        if ((w->input && !cfg->capacity[w->input - 'A']) ||
            (w->output && !cfg->capacity[w->output - 'A'])) {
            fprintf(stderr, "Satır %zu: %c%d tanımsız tampon kullanıyor.\n",
                    w->route_line, w->kind, w->id);
            return false;
        }
    }
    if (cfg->worker_count < 3) {
        fprintf(stderr, "En az 3 iş parçacığı gerekli.\n");
        return false;
    }
    warn_flow(cfg);
    return true;
}

bool config_load(const char *path, Config *cfg)
{
    FILE *file = fopen(path, "r");
    if (!file) {
        perror(path);
        return false;
    }

    char *text = NULL;
    size_t capacity = 0, line = 0;
    ssize_t length;
    bool ok = true;
    while ((length = getline(&text, &capacity, file)) >= 0) {
        ++line;
        // Bazı Windows editörleri UTF-8 dosyasının başına BOM ekler.
        char *start = text;
        if (line == 1 && length >= 3 && memcmp(text, "\xef\xbb\xbf", 3) == 0)
            start += 3;
        const char *error = memchr(text, 0, (size_t)length)
                          ? "Geçersiz metin." : parse_line(cfg, start, line);
        if (error) {
            fprintf(stderr, "Satır %zu: %s\n", line, error);
            ok = false;
            break;
        }
    }
    if (ok && !feof(file)) {
        perror(path);
        ok = false;
    }
    free(text);
    fclose(file);
    if (!ok || !validate(cfg)) {
        config_free(cfg);
        return false;
    }
    return true;
}

void config_free(Config *cfg)
{
    free(cfg->workers);
    *cfg = (Config){0};
}

void config_print(const Config *cfg)
{
    printf("Çalışma süresi: %d saniye\n", cfg->duration_s);
    for (int i = 0; i < BUFFER_COUNT; ++i)
        if (cfg->capacity[i])
            printf("Tampon %c: %d\n", 'A' + i, cfg->capacity[i]);

    printf("İş parçacığı sayısı: %zu\n", cfg->worker_count);
    for (size_t i = 0; i < cfg->worker_count; ++i) {
        const WorkerConfig *w = &cfg->workers[i];
        if (w->input)
            printf("%c>", w->input);
        printf("%c%d", w->kind, w->id);
        if (w->output)
            printf(">%c", w->output);
        printf("  (%d ms)\n", w->delay_ms);
    }
}
