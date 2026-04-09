#include "utils/trim.h"
#include "ccode/utils/stddefs.h"

int ccode_is_whitespace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

char *ccode_trim_end(char *str) {
  if (str == NULL) return NULL;
  size_t len = strlen(str);
  while (len > 0 && ccode_is_whitespace(str[len - 1])) {
    str[--len] = '\0';
  }
  return str;
}

char *ccode_trim_start(char *str) {
  if (str == NULL) return NULL;
  while (*str && ccode_is_whitespace(*str)) {
    str++;
  }
  return str;
}

char *ccode_trim(char *str) {
  if (str == NULL) return NULL;
  return ccode_trim_end(ccode_trim_start(str));
}

char *ccode_trim_new(const char *str) {
  if (str == NULL) return NULL;
  const char *start = str;
  const char *end = str + strlen(str);
  
  while (start < end && ccode_is_whitespace(*start)) start++;
  while (end > start && ccode_is_whitespace(end[-1])) end--;
  
  size_t len = (size_t)(end - start);
  char *result = (char *)malloc(len + 1);
  if (result != NULL) {
    memcpy(result, start, len);
    result[len] = '\0';
  }
  return result;
}

char *ccode_trim_and_copy(const char *str, char *dest, size_t dest_size) {
  if (str == NULL || dest == NULL || dest_size == 0) return NULL;
  
  const char *start = str;
  const char *end = str + strlen(str);
  
  while (start < end && ccode_is_whitespace(*start)) start++;
  while (end > start && ccode_is_whitespace(end[-1])) end--;
  
  size_t len = (size_t)(end - start);
  if (len >= dest_size) len = dest_size - 1;
  
  memcpy(dest, start, len);
  dest[len] = '\0';
  return dest;
}