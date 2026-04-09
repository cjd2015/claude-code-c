#ifndef CCODE_UTILS_DIFF_H
#define CCODE_UTILS_DIFF_H

#include <stddef.h>

#define CCODE_DIFF_CONTEXT_LINES 3

typedef struct {
  int old_start;
  int old_lines;
  int new_start;
  int new_lines;
  char **lines;
  int line_count;
} ccode_diff_hunk;

typedef struct {
  ccode_diff_hunk *hunks;
  int hunk_count;
  char *old_file;
  char *new_file;
} ccode_diff_result;

ccode_diff_result *ccode_diff_create(void);
void ccode_diff_free(ccode_diff_result *result);

char *ccode_escape_for_diff(const char *str);
char *ccode_unescape_from_diff(const char *str);

ccode_diff_result *ccode_compute_diff(const char *old_content, const char *new_content, int ignore_whitespace);

int ccode_count_added_lines(const ccode_diff_result *result);
int ccode_count_removed_lines(const ccode_diff_result *result);

#endif