#ifndef GRUP60_UTILS_H
#define GRUP60_UTILS_H

#include <stdbool.h>

// Metnin başını ve sonunu kırpar. Sonuç aynı bellek alanını kullanır.
char *trim(char *text);

// İlk ayırıcıyı sonlandırıcı ile değiştirir ve sağ kısmı döndürür.
char *split_once(char *text, char separator);

// Yalnızca 1 ile INT_MAX arasındaki onluk tamsayıları kabul eder.
bool positive_int(const char *text, int *result);

#endif
