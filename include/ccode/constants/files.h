#ifndef CCODE_CONSTANTS_FILES_H
#define CCODE_CONSTANTS_FILES_H

#include <stdbool.h>

#define BINARY_CHECK_SIZE 8192

int ccode_has_binary_extension(const char *file_path);
int ccode_is_binary_content(const unsigned char *buffer, size_t length);

extern const char *const BINARY_EXTENSIONS[];
extern const int BINARY_EXTENSIONS_COUNT;

#endif