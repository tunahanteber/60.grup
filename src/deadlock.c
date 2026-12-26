#include "deadlock.h"
#include <errno.h>

bool deadlock_cycle(const Activity *start)
{
    // Her düğümden en fazla bir bekleme kenarı çıkar. Yeni kenarın
    // sahibine geri dönebiliyorsak bu çalışan döngünün bir parçasıdır.
    const Monitor *m = start->monitor;
    const Activity *p = start;
    for (size_t step = 0; step < m->count; ++step) {
        if (p->waiting != WAIT_MUTEX)
            return false;
        p = m->owner[p->resource - 'A'];
        if (!p)
            return false;
        if (p == start)
            return true;
    }
    return false;
}

static void release(Buffer *b, BufferObserver obs)
{
    obs.emit(obs.context, BUF_RELEASE, b->name, 0);
    pthread_mutex_unlock(&b->mutex);
}

// Sadece deney 3'te, C1 ve C2'nin normal işinden önce bir kez çalışır.
// İki gerçek tampon kilidi kullanılır. Kuyruklara sahte veri konmaz.
int deadlock_probe(LockDemo *demo, Worker *w)
{
    if (!demo || !w || !w->input || !w->output || w->input == w->output ||
        !w->observer.emit || !w->observer.context || !w->stop)
        return EINVAL;
    Buffer *first = w->input, *second = w->output;
    BufferObserver obs = w->observer;
    int err = pthread_mutex_lock(&first->mutex);
    if (err)
        return err;
    obs.emit(obs.context, BUF_LOCKED, first->name, 0);
    atomic_fetch_add(&demo->arrived, 1);

    // Eş çalışan başlatılamazsa ilk kilit sonsuza dek tutulmamalı.
    for (int i = 0; atomic_load(&demo->arrived) < 2; ++i) {
        if (i == 1000 || atomic_load(w->stop)) {
            release(first, obs);
            return ECANCELED;
        }
        nanosleep(&(struct timespec){.tv_nsec = 1000000L}, NULL);
    }

    err = pthread_mutex_trylock(&second->mutex);
    if (err == EBUSY) {
        struct timespec limit;
        if (clock_gettime(CLOCK_REALTIME, &limit)) {
            err = errno;
            release(first, obs);
            return err;
        }
        // timedlock mutlak saat kullanır. Ölçüm ise monotonik saatle yapılır.
        limit.tv_nsec += 250000000L;
        if (limit.tv_nsec >= 1000000000L) {
            ++limit.tv_sec;
            limit.tv_nsec -= 1000000000L;
        }
        obs.emit(obs.context, BUF_CONTENDED, second->name, 0);
        err = pthread_mutex_timedlock(&second->mutex, &limit);
        if (err)
            monitor_timeout(obs, second->name);
    }
    if (!err) {
        obs.emit(obs.context, BUF_LOCKED, second->name, 0);
        release(second, obs);
    }
    release(first, obs);
    // Birinin geri çekilmesi döngüyü kırar. Zaman aşımı tek başına tespit değildir.
    return err == ETIMEDOUT ? 0 : err;
}
