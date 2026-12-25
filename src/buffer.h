#ifndef GRUP60_BUFFER_H
#define GRUP60_BUFFER_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// İzleyici bu olayları her çalışan için ayrı bir bağlam üzerinden alabilir.
typedef enum {
    BUF_CONTENDED, BUF_LOCKED, BUF_RELEASE,
    BUF_WAIT_FULL, BUF_WAIT_EMPTY, BUF_RESUMED,
    BUF_PUT, BUF_TAKE
} BufferEvent;

typedef struct {
    void (*emit)(void *context, BufferEvent event, char name, int value);
    void *context;
} BufferObserver;

typedef struct {
    char name;
    int *items;
    size_t capacity, head, tail, count;
    uint64_t puts, takes;
    bool closed;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty, not_full;
} Buffer;

// İşlevler başarıda 0, hatada errno türünde bir kod döndürür.
// Kapanmış tampon üzerinde ekleme ve çıkarma ECANCELED döndürür.
int buffer_init(Buffer *b, char name, size_t capacity);
int buffer_put(Buffer *b, int value, const BufferObserver *observer);
int buffer_take(Buffer *b, int *result, const BufferObserver *observer);
int buffer_close(Buffer *b);
void buffer_destroy(Buffer *b);

#endif
