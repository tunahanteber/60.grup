#include "utils.h"

#include <ctype.h>
#include <limits.h>
#include <string.h>

char *trim(char *text)
{
    while (isspace((unsigned char)*text))
        ++text;

    size_t length = strlen(text);
    while (length && isspace((unsigned char)text[length - 1]))
        text[--length] = '\0';
    return text;
}

char *split_once(char *text, char separator)
{
    char *p = strchr(text, separator);
    if (!p)
        return NULL;
    *p = '\0';
    return trim(p + 1);
}

bool positive_int(const char *text, int *result)
{
    int value = 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9')
            return false;
        int digit = *text - '0';
        // Taşmayı, çarpma ve toplama yapılmadan önce denetle.
        if (value > (INT_MAX - digit) / 10)
            return false;
        value = value * 10 + digit;
    }
    if (value == 0)
        return false;
    *result = value;
    return true;
}
