#ifndef CCODE_UTILS_TRIM_H
#define CCODE_UTILS_TRIM_H

#include <stddef.h>

char *ccode_trim(char *str);
char *ccode_trim_start(char *str);
char *ccode_trim_end(char *str);
char *ccode_trim_new(const char *str);
int ccode_is_whitespace(char c);
char *ccode_trim_and_copy(const char *str, char *dest, size_t dest_size);

#endif