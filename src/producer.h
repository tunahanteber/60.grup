#ifndef GRUP60_PRODUCER_H
#define GRUP60_PRODUCER_H

// pthread_create için giriş işlevi. Argüman bir Worker adresidir.
void *producer_run(void *arg);

#endif
