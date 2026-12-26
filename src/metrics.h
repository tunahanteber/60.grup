#ifndef GRUP60_METRICS_H
#define GRUP60_METRICS_H

#include "monitor.h"

// Her çalışan join edildikten sonra, yapılandırma silinmeden çağrılır.
// Sıra, Config.workers ile aynı olmalıdır. Negatif CPU süresi ölçüm yok demektir.
int metrics_report(FILE *out, const Monitor *m, const Worker *workers,
                   double seconds, double cpu_seconds);

#endif
