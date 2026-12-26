#ifndef GRUP60_MONITOR_H
#define GRUP60_MONITOR_H

#include "worker.h"
#include <stdio.h>
#include <time.h>

// Bir çalışan aynı anda yalnızca bir kaynağı bekleyebilir.
typedef enum { FREE_TO_RUN, WAIT_MUTEX, WAIT_FULL, WAIT_EMPTY } WaitKind;
typedef struct Monitor Monitor;
typedef struct {
    Monitor *monitor;
    const WorkerConfig *config;
    WaitKind waiting;
    char resource;
    double since_ms, blocked_ms, mutex_ms;
    uint64_t waits, contentions, full, empty;
} Activity;

struct Monitor {
    pthread_mutex_t guard;
    Activity *activity;
    size_t count;
    Activity *owner[BUFFER_COUNT];
    uint64_t cycles;
    FILE *log;
    struct timespec start;
};

// Config ve isteğe bağlı kayıt dosyası, izleyiciden uzun yaşamalıdır.
// Çalışanlar başladıktan sonra durum yalnız guard altında okunur.
int monitor_init(Monitor *m, const Config *cfg, FILE *log);
BufferObserver monitor_observer(Monitor *m, size_t index);
void monitor_timeout(BufferObserver observer, char resource);
void monitor_destroy(Monitor *m);

#endif
