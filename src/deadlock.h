#ifndef GRUP60_DEADLOCK_H
#define GRUP60_DEADLOCK_H

#include "monitor.h"

// Yalnızca izleyici kilidi altında, yeni bekleme kaydı için çağrılır.
bool deadlock_cycle(const Activity *start);

// Deney 3 için tek kullanımlık buluşma sayacı. İki çalışan aynı nesneyi alır.
typedef struct { atomic_int arrived; } LockDemo;
int deadlock_probe(LockDemo *demo, Worker *worker);

#endif
