#include "consumer.h"
#include "worker.h"

#include <errno.h>
#include <limits.h>

void *consumer_run(void *arg)
{
    Worker *self = arg;
    while (!atomic_load(self->stop)) {
        int value;
        int err = buffer_take(self->input, &value, &self->observer);
        if (err) {
            if (err != ECANCELED)
                self->error = err;
            break;
        }
        ++self->consumed;

        // Burada giriş kilidi bırakılmıştır. İşlem sürerken diğer çalışanlar
        // aynı tampona erişebilir. İkinci tamponu da ilk kilidi tutmadan bekle.
        if (!worker_delay(self))
            break;
        if (self->output) {
            // Örnek dönüşüm: sayıyı bir artır ve taşmayı önle.
            int result = value == INT_MAX ? 1 : value + 1;
            err = buffer_put(self->output, result, &self->observer);
            if (err) {
                if (err != ECANCELED)
                    self->error = err;
                break;
            }
            ++self->produced;
        }
        // Süre dolduğunda işlemde kalan öğe tamamlanan işlere eklenmez.
        ++self->completed;
    }
    return NULL;
}
