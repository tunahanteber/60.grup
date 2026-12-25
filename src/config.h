#ifndef GRUP60_CONFIG_H
#define GRUP60_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

enum { BUFFER_COUNT = 26 };

typedef struct {
    char kind;        // P üretici, C tüketici
    int id;           // P1 ve C1 farklı çalışanlardır.
    char input;       // Üreticide giriş yoktur (0).
    char output;      // Son tüketicide çıkış yoktur (0).
    int delay_ms;
    size_t route_line, time_line;
} WorkerConfig;

typedef struct {
    int duration_s;
    int capacity[BUFFER_COUNT]; // A için 0, B için 1. Kapasite 0 ise tanımsız.
    WorkerConfig *workers;
    size_t worker_count;
} Config;

// Boş bir Config verilir. Başarılı okumadan sonra config_free çağrılır.
bool config_load(const char *path, Config *config);
void config_free(Config *config);
void config_print(const Config *config);

#endif
