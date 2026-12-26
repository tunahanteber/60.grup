#ifndef GRUP60_LOGGER_H
#define GRUP60_LOGGER_H

#include "monitor.h"

// Yazma sırasını çağıran tarafın izleyici kilidi korur.
void logger_event(FILE *out, double ms, const Activity *a,
                  BufferEvent event, char name, int value);
void logger_timeout(FILE *out, double ms, const Activity *a, char name);
void logger_cycle(FILE *out, double ms, const Activity *start);

#endif
