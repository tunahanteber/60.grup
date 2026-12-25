#include "buffer.h"

#include <errno.h>
#include <stdlib.h>

int buffer_init(Buffer *b, char name, size_t capacity)
{
    if (!b || !capacity || capacity > SIZE_MAX / sizeof(int))
        return EINVAL;
    *b = (Buffer){.name = name, .capacity = capacity};
    b->items = calloc(capacity, sizeof *b->items);
    if (!b->items)
        return ENOMEM;

    // Kurulum yarıda kalırsa sadece kurulmuş kaynakları ters sırayla bırak.
    int err = pthread_mutex_init(&b->mutex, NULL);
    if (err)
        goto free_items;
    err = pthread_cond_init(&b->not_empty, NULL);
    if (err)
        goto free_mutex;
    err = pthread_cond_init(&b->not_full, NULL);
    if (!err)
        return 0;
    pthread_cond_destroy(&b->not_empty);
free_mutex:
    pthread_mutex_destroy(&b->mutex);
free_items:
    free(b->items);
    b->items = NULL;
    return err;
}

static void notify(const BufferObserver *observer, BufferEvent event,
                   char name, int value)
{
    if (observer && observer->emit)
        observer->emit(observer->context, event, name, value);
}

// Bir kilit denemesi yeterlidir. Kilit doluysa işlemciyi meşgul etmeden bekle.
static int acquire(Buffer *b, const BufferObserver *observer)
{
    int err = pthread_mutex_trylock(&b->mutex);
    if (err == EBUSY) {
        notify(observer, BUF_CONTENDED, b->name, 0);
        err = pthread_mutex_lock(&b->mutex);
    }
    if (!err)
        notify(observer, BUF_LOCKED, b->name, 0);
    return err;
}

// İki işlem aynı bekleme ve kapanış kurallarını kullanır.
// put doğruysa *value girdi, yanlışsa çıktı olarak kullanılır.
static int transfer(Buffer *b, bool put, int *value, const BufferObserver *observer)
{
    if (!b || !value)
        return EINVAL;
    int err = acquire(b, observer);
    if (err)
        return err;

    // Uyanan çalışan kilidi alana kadar başka bir çalışan koşulu değiştirebilir.
    // Bu yüzden her uyanıştan sonra kapasiteyi yeniden denetliyoruz.
    while (!b->closed && (put ? b->count == b->capacity : b->count == 0)) {
        notify(observer, put ? BUF_WAIT_FULL : BUF_WAIT_EMPTY, b->name, 0);
        notify(observer, BUF_RELEASE, b->name, 0);
        // Bekleme, mutex'i atomik olarak bırakır. Dönüşte mutex yeniden alınır.
        err = pthread_cond_wait(put ? &b->not_full : &b->not_empty, &b->mutex);
        notify(observer, BUF_LOCKED, b->name, 0);
        notify(observer, BUF_RESUMED, b->name, 0);
        if (err)
            break;
    }

    if (!err && b->closed)
        err = ECANCELED;
    if (!err && put) {
        b->items[b->tail] = *value;
        b->tail = (b->tail + 1) % b->capacity;
        ++b->count;
        ++b->puts;
        notify(observer, BUF_PUT, b->name, *value);
        pthread_cond_signal(&b->not_empty);
    } else if (!err) {
        // Baş indisini ilerletmek öğeyi mantıksal olarak kuyruktan çıkarır.
        *value = b->items[b->head];
        b->head = (b->head + 1) % b->capacity;
        --b->count;
        ++b->takes;
        notify(observer, BUF_TAKE, b->name, *value);
        pthread_cond_signal(&b->not_full);
    }
    notify(observer, BUF_RELEASE, b->name, 0);
    int unlock_err = pthread_mutex_unlock(&b->mutex);
    return err ? err : unlock_err;
}

int buffer_put(Buffer *b, int value, const BufferObserver *observer)
{
    return transfer(b, true, &value, observer);
}

int buffer_take(Buffer *b, int *result, const BufferObserver *observer)
{
    return transfer(b, false, result, observer);
}

int buffer_close(Buffer *b)
{
    int err = pthread_mutex_lock(&b->mutex);
    if (err)
        return err;
    b->closed = true;
    // Süre bittiğinde yalnız bir çalışanı değil, bütün bekleyenleri uyandır.
    pthread_cond_broadcast(&b->not_empty);
    pthread_cond_broadcast(&b->not_full);
    return pthread_mutex_unlock(&b->mutex);
}

// Bütün çalışanlara pthread_join uygulandıktan sonra çağrılmalıdır.
void buffer_destroy(Buffer *b)
{
    pthread_cond_destroy(&b->not_full);
    pthread_cond_destroy(&b->not_empty);
    pthread_mutex_destroy(&b->mutex);
    free(b->items);
    b->items = NULL;
}
