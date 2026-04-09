#ifndef CCODE_STRING_H
#define CCODE_STRING_H

#include <stddef.h>

char *ccode_strdup(const char *str);
char *ccode_strndup(const char *str, size_t n);
int ccode_str_starts_with(const char *str, const char *prefix);
int ccode_str_ends_with(const char *str, const char *suffix);
char *ccode_str_to_upper(const char *str);
char *ccode_str_to_lower(const char *str);
char *ccode_str_capitalize(const char *str);
char **ccode_str_split(const char *str, char delimiter, size_t *count);
void ccode_str_free_split(char **parts, size_t count);
char *ccode_str_join(const char **parts, size_t count, const char *delimiter);
char *ccode_str_trim_new(const char *str);
int ccode_str_trim_inplace(char *str);
char *ccode_str_replace(const char *str, const char *old, const char *new_str);
char *ccode_str_replace_all(const char *str, const char *old, const char *new_str);
char *ccode_str_escape_shell(const char *str);
char *ccode_str_escape_json(const char *str);
char *ccode_str_template(const char *template, const char *(*get_var)(const char *key, void *ctx), void *ctx);
size_t ccode_str_count(const char *str, char c);
char *ccode_str_repeat(const char *str, int count);
int ccode_str_contains(const char *haystack, const char *needle);
char *ccode_str_substring(const char *str, size_t start, size_t len);
char *ccode_str_strip_prefix(const char *str, const char *prefix);
char *ccode_str_strip_suffix(const char *str, const char *suffix);

#endif