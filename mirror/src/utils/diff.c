#include "utils/diff.h"
#include "ccode/utils/stddefs.h"

#define AMPERSAND_TOKEN "<<:AMPERSAND_TOKEN:>>"
#define DOLLAR_TOKEN "<<:DOLLAR_TOKEN:>>"

static char *replace_all(const char *str, const char *old, const char *new);

char *ccode_escape_for_diff(const char *str) {
  if (str == NULL) return NULL;
  char *tmp = replace_all(str, "&", AMPERSAND_TOKEN);
  if (tmp == NULL) return NULL;
  char *result = replace_all(tmp, "$", DOLLAR_TOKEN);
  free(tmp);
  return result;
}

char *ccode_unescape_from_diff(const char *str) {
  if (str == NULL) return NULL;
  char *tmp = replace_all(str, AMPERSAND_TOKEN, "&");
  if (tmp == NULL) return NULL;
  char *result = replace_all(tmp, DOLLAR_TOKEN, "$");
  free(tmp);
  return result;
}

static char *replace_all(const char *str, const char *old, const char *new) {
  if (str == NULL || old == NULL || new == NULL) return NULL;
  
  size_t old_len = strlen(old);
  size_t new_len = strlen(new);
  
  size_t count = 0;
  const char *p = str;
  while ((p = strstr(p, old)) != NULL) {
    count++;
    p += old_len;
  }
  
  size_t result_len = strlen(str) + count * ((long)new_len - (long)old_len);
  char *result = (char *)malloc(result_len + 1);
  if (result == NULL) return NULL;
  
  const char *src = str;
  char *dest = result;
  while (*src) {
    const char *match = strstr(src, old);
    if (match == NULL) {
      strcpy(dest, src);
      break;
    }
    size_t prefix_len = (size_t)(match - src);
    memcpy(dest, src, prefix_len);
    dest += prefix_len;
    memcpy(dest, new, new_len);
    dest += new_len;
    src = match + old_len;
  }
  *dest = '\0';
  return result;
}

static char **split_lines(const char *str, int *out_count) {
  if (str == NULL || out_count == NULL) {
    if (out_count) *out_count = 0;
    return NULL;
  }
  
  int capacity = 64;
  char **lines = (char **)malloc(capacity * sizeof(char *));
  if (lines == NULL) return NULL;
  
  const char *start = str;
  const char *p = str;
  int count = 0;
  
  while (*p) {
    if (*p == '\n') {
      size_t len = (size_t)(p - start);
      char *line = (char *)malloc(len + 1);
      if (line == NULL) continue;
      memcpy(line, start, len);
      line[len] = '\0';
      
      if (count >= capacity) {
        capacity *= 2;
        char **tmp = (char **)realloc(lines, capacity * sizeof(char *));
        if (tmp == NULL) {
          free(line);
          for (int i = 0; i < count; i++) free(lines[i]);
          free(lines);
          return NULL;
        }
        lines = tmp;
      }
      lines[count++] = line;
      start = p + 1;
    }
    p++;
  }
  
  if (*start) {
    char *line = (char *)malloc(strlen(start) + 1);
    if (line != NULL) {
      strcpy(line, start);
      if (count >= capacity) {
        capacity *= 2;
        char **tmp = (char **)realloc(lines, capacity * sizeof(char *));
        if (tmp == NULL) {
          free(line);
          for (int i = 0; i < count; i++) free(lines[i]);
          free(lines);
          return NULL;
        }
        lines = tmp;
      }
      lines[count++] = line;
    }
  }
  
  *out_count = count;
  return lines;
}

static int is_whitespace_line(const char *line) {
  while (*line) {
    if (!isspace((unsigned char)*line)) return 0;
    line++;
  }
  return 1;
}

static int lines_equal(const char *a, const char *b, int ignore_ws) {
  if (ignore_ws) {
    while (*a && *b) {
      while (isspace((unsigned char)*a)) a++;
      while (isspace((unsigned char)*b)) b++;
      if (*a != *b) return 0;
      if (*a) { a++; b++; }
    }
    while (isspace((unsigned char)*a)) a++;
    while (isspace((unsigned char)*b)) b++;
    return *a == *b;
  }
  return strcmp(a, b) == 0;
}

ccode_diff_result *ccode_compute_diff(const char *old_content, const char *new_content, int ignore_whitespace) {
  if (old_content == NULL || new_content == NULL) return NULL;
  
  char *escaped_old = ccode_escape_for_diff(old_content);
  char *escaped_new = ccode_escape_for_diff(new_content);
  if (escaped_old == NULL || escaped_new == NULL) {
    if (escaped_old) free(escaped_old);
    if (escaped_new) free(escaped_new);
    return NULL;
  }
  
  int old_count = 0, new_count = 0;
  char **old_lines = split_lines(escaped_old, &old_count);
  char **new_lines = split_lines(escaped_new, &new_count);
  
  free(escaped_old);
  free(escaped_new);
  
  if (old_lines == NULL || new_lines == NULL) {
    if (old_lines) { for (int i = 0; i < old_count; i++) free(old_lines[i]); free(old_lines); }
    if (new_lines) { for (int i = 0; i < new_count; i++) free(new_lines[i]); free(new_lines); }
    return NULL;
  }
  
  ccode_diff_result *result = (ccode_diff_result *)malloc(sizeof(ccode_diff_result));
  if (result == NULL) {
    for (int i = 0; i < old_count; i++) free(old_lines[i]);
    free(old_lines);
    for (int i = 0; i < new_count; i++) free(new_lines[i]);
    free(new_lines);
    return NULL;
  }
  
  result->hunks = NULL;
  result->hunk_count = 0;
  result->old_file = NULL;
  result->new_file = NULL;
  
  int hunk_capacity = 16;
  result->hunks = (ccode_diff_hunk *)malloc(hunk_capacity * sizeof(ccode_diff_hunk));
  if (result->hunks == NULL) {
    free(result);
    for (int i = 0; i < old_count; i++) free(old_lines[i]);
    free(old_lines);
    for (int i = 0; i < new_count; i++) free(new_lines[i]);
    free(new_lines);
    return NULL;
  }
  
  int i = 0, j = 0;
  int context = CCODE_DIFF_CONTEXT_LINES;
  int hunk_start_old = -1, hunk_start_new = -1;
  int old_idx = 0, new_idx = 0;
  
  while (i < old_count || j < new_count) {
    int match_old = -1, match_new = -1;
    
    for (int look_ahead = 0; look_ahead < context + 1 && i + look_ahead < old_count; look_ahead++) {
      for (int look_b = 0; j + look_b < new_count; look_b++) {
        if (lines_equal(old_lines[i + look_ahead], new_lines[j + look_b], ignore_whitespace)) {
          match_old = i + look_ahead;
          match_new = j + look_b;
          break;
        }
      }
      if (match_old != -1) break;
    }
    
    if (match_old == -1) {
      int added = 0, removed = 0;
      while (i < old_count && j < new_count && !lines_equal(old_lines[i], new_lines[j], ignore_whitespace)) {
        if (removed == 0 || added == 0) {
          if (hunk_start_old == -1) {
            hunk_start_old = i > context ? i - context : 0;
            hunk_start_new = j > context ? j - context : 0;
            old_idx = hunk_start_old;
            new_idx = hunk_start_new;
          }
        }
        if (old_lines[i][0] == '-') removed++;
        else removed++;
        i++;
        if (new_lines[j][0] == '+') added++;
        else added++;
        j++;
      }
      
      if (hunk_start_old != -1 && removed > 0) {
        int hunk_old_start = old_idx;
        int hunk_old_lines = i - old_idx;
        int hunk_new_start = new_idx;
        int hunk_new_lines = j - new_idx;
        
        int line_capacity = hunk_old_lines + hunk_new_lines + context * 2;
        char **hunk_lines = (char **)malloc(line_capacity * sizeof(char *));
        int line_idx = 0;
        
        for (int k = hunk_old_start; k < hunk_old_start + context && k < i; k++) {
          char *unesc = ccode_unescape_from_diff(old_lines[k]);
          if (unesc) {
            hunk_lines[line_idx] = unesc;
            line_idx++;
          }
        }
        
        for (int k = i - removed; k < i + added && k < new_count; k++) {
          char *unesc = ccode_unescape_from_diff(new_lines[k]);
          if (unesc) {
            hunk_lines[line_idx] = unesc;
            line_idx++;
          }
        }
        
        if (result->hunk_count >= hunk_capacity) {
          hunk_capacity *= 2;
          ccode_diff_hunk *tmp = (ccode_diff_hunk *)realloc(result->hunks, hunk_capacity * sizeof(ccode_diff_hunk));
          if (tmp == NULL) continue;
          result->hunks = tmp;
        }
        
        result->hunks[result->hunk_count].old_start = hunk_old_start + 1;
        result->hunks[result->hunk_count].old_lines = hunk_old_lines;
        result->hunks[result->hunk_count].new_start = hunk_new_start + 1;
        result->hunks[result->hunk_count].new_lines = hunk_new_lines;
        result->hunks[result->hunk_count].lines = hunk_lines;
        result->hunks[result->hunk_count].line_count = line_idx;
        result->hunk_count++;
        
        old_idx = i;
        new_idx = j;
      }
      hunk_start_old = -1;
    } else {
      i = match_old + 1;
      j = match_new + 1;
      old_idx = i;
      new_idx = j;
      hunk_start_old = -1;
    }
  }
  
  for (int k = 0; k < old_count; k++) free(old_lines[k]);
  free(old_lines);
  for (int k = 0; k < new_count; k++) free(new_lines[k]);
  free(new_lines);
  
  return result;
}

int ccode_count_added_lines(const ccode_diff_result *result) {
  if (result == NULL) return 0;
  int count = 0;
  for (int h = 0; h < result->hunk_count; h++) {
    for (int l = 0; l < result->hunks[h].line_count; l++) {
      if (result->hunks[h].lines[l][0] == '+') count++;
    }
  }
  return count;
}

int ccode_count_removed_lines(const ccode_diff_result *result) {
  if (result == NULL) return 0;
  int count = 0;
  for (int h = 0; h < result->hunk_count; h++) {
    for (int l = 0; l < result->hunks[h].line_count; l++) {
      if (result->hunks[h].lines[l][0] == '-') count++;
    }
  }
  return count;
}

ccode_diff_result *ccode_diff_create(void) {
  return (ccode_diff_result *)calloc(1, sizeof(ccode_diff_result));
}

void ccode_diff_free(ccode_diff_result *result) {
  if (result == NULL) return;
  for (int h = 0; h < result->hunk_count; h++) {
    for (int l = 0; l < result->hunks[h].line_count; l++) {
      free(result->hunks[h].lines[l]);
    }
    free(result->hunks[h].lines);
  }
  free(result->hunks);
  free(result->old_file);
  free(result->new_file);
  free(result);
}