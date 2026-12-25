#include "worker.h"

#include <errno.h>
#include <time.h>

bool worker_delay(Worker *worker)
{
    int remaining_ms = worker->config->delay_ms;
    // sleep() tam saniye aldığı için milisaniyelik aralıkları nanosleep ile
    // uygula. Uzun bir sürenin kapanışı geciktirmemesi için parçalara böl.
    while (remaining_ms > 0 && !atomic_load(worker->stop)) {
        int part = remaining_ms > 20 ? 20 : remaining_ms;
        struct timespec wait = {.tv_sec = 0, .tv_nsec = part * 1000000L};
        while (nanosleep(&wait, &wait) != 0) {
            if (errno != EINTR) {
                worker->error = errno;
                return false;
            }
            if (atomic_load(worker->stop))
                return false;
        }
        remaining_ms -= part;
    }
    return !atomic_load(worker->stop);
}
