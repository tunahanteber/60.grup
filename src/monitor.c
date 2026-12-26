#include "monitor.h"
#include "logger.h"
#include "deadlock.h"
#include <errno.h>
#include <stdlib.h>

int monitor_init(Monitor *m, const Config *cfg, FILE *log)
{
    if (!m || !cfg || !cfg->worker_count || !cfg->workers)
        return EINVAL;
    *m = (Monitor){.count = cfg->worker_count, .log = log};
    if (clock_gettime(CLOCK_MONOTONIC, &m->start))
        return errno;
    m->activity = calloc(m->count, sizeof *m->activity);
    if (!m->activity)
        return ENOMEM;
    int err = pthread_mutex_init(&m->guard, NULL);
    if (err) {
        free(m->activity);
        m->activity = NULL;
        return err;
    }
    for (size_t i = 0; i < m->count; ++i) {
        m->activity[i].monitor = m;
        m->activity[i].config = &cfg->workers[i];
    }
    return 0;
}

static double elapsed_ms(const Monitor *m)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - m->start.tv_sec) * 1000.0 +
           (t.tv_nsec - m->start.tv_nsec) / 1e6;
}

static void finish_wait(Activity *a, double now)
{
    if (a->waiting == FREE_TO_RUN)
        return;
    double delta = now - a->since_ms;
    a->blocked_ms += delta;
    if (a->waiting == WAIT_MUTEX)
        a->mutex_ms += delta;
    a->waiting = FREE_TO_RUN;
    a->resource = 0;
}

// Bu işlev tampon mutex'i altında da çağrılır. İzleyici hiçbir noktada
// tampon kilidi almaz. Böylece gözlemci kendi kilit döngüsünü oluşturmaz.
static void observe(void *context, BufferEvent event, char name, int value)
{
    Activity *a = context;
    Monitor *m = a->monitor;
    pthread_mutex_lock(&m->guard);
    double now = elapsed_ms(m);
    Activity **owner = &m->owner[name - 'A'];
    logger_event(m->log, now, a, event, name, value);

    switch (event) {
    case BUF_CONTENDED:
    case BUF_WAIT_EMPTY:
    case BUF_WAIT_FULL:
        a->since_ms = now;
        a->resource = name;
        ++a->waits;
        if (event == BUF_CONTENDED) {
            a->waiting = WAIT_MUTEX;
            ++a->contentions;
            // Yalnız yeni bir kenar eklendiğinde ara. Mevcut döngüye
            // dışarıdan bağlanan bir çalışan aynı olayı tekrar saydırmaz.
            if (deadlock_cycle(a)) {
                ++m->cycles;
                logger_cycle(stderr, now, a);
                if (m->log && m->log != stderr)
                    logger_cycle(m->log, now, a);
            }
        } else if (event == BUF_WAIT_FULL) {
            a->waiting = WAIT_FULL;
            ++a->full;
        } else {
            a->waiting = WAIT_EMPTY;
            ++a->empty;
        }
        break;
    case BUF_LOCKED:
        *owner = a;
        if (a->waiting == WAIT_MUTEX)
            finish_wait(a, now);
        break;
    case BUF_RELEASE:
        *owner = NULL;
        // Koşul beklerken mutex bırakılır, bekleme devam eder.
        break;
    case BUF_RESUMED:
        finish_wait(a, now);
        break;
    case BUF_PUT:
    case BUF_TAKE:
        break;
    }
    pthread_mutex_unlock(&m->guard);
}

BufferObserver monitor_observer(Monitor *m, size_t index)
{
    // Yanlış çalışan indisi bellek sınırının dışına taşmamalı.
    if (!m || !m->activity || index >= m->count)
        return (BufferObserver){0};
    return (BufferObserver){observe, &m->activity[index]};
}

// Zaman aşımı da grafikten bir kenar siler. Alınmayan kilide sahiplik yazılmaz.
void monitor_timeout(BufferObserver observer, char resource)
{
    if (observer.emit != observe || !observer.context)
        return;
    Activity *a = observer.context;
    Monitor *m = a->monitor;
    pthread_mutex_lock(&m->guard);
    double now = elapsed_ms(m);
    finish_wait(a, now);
    logger_timeout(m->log, now, a, resource);
    pthread_mutex_unlock(&m->guard);
}

void monitor_destroy(Monitor *m)
{
    pthread_mutex_destroy(&m->guard);
    free(m->activity);
    m->activity = NULL;
}
