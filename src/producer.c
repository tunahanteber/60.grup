#include "producer.h"
#include "worker.h"

#include <errno.h>
#include <limits.h>

void *producer_run(void *arg)
{
    Worker *self = arg;
    // Her üretici kendi sayacını kullanır. Ortak bir rastgele sayı
    // üretecine erişmek için ikinci bir kilide gerek kalmaz.
    int value = self->config->id;
    while (worker_delay(self)) {
        int err = buffer_put(self->output, value, &self->observer);
        if (err) {
            if (err != ECANCELED)
                self->error = err;
            break;
        }
        ++self->produced;
        value = value == INT_MAX ? 1 : value + 1;
    }
    return NULL;
}
