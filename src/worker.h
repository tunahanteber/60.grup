#ifndef GRUP60_WORKER_H
#define GRUP60_WORKER_H

#include "buffer.h"
#include "config.h"

#include <stdatomic.h>

// Her çalışan için ayrı bir Worker oluşturulur. Sayaçları sadece o çalışan
// günceller. Ana iş parçacığı sonuçları pthread_join sonrasında okur.
typedef struct {
    const WorkerConfig *config;
    Buffer *input, *output;
    const atomic_bool *stop;
    BufferObserver observer;
    uint64_t produced, consumed, completed;
    int error;
} Worker;

// Kapanma istenmişse veya zamanlama hatası oluşmuşsa false döner.
bool worker_delay(Worker *worker);

#endif
