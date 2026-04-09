#include "ccode/tool.h"

#include "ccode/utils/stddefs.h"

static char ccode_fold_char(char value) {
  return (char)tolower((unsigned char)value);
}

static int ccode_char_match(char left, char right) {
  if (left == '-' || left == '_' || left == ' ') {
    left = '-';
  }
  if (right == '-' || right == '_' || right == ' ') {
    right = '-';
  }
  return ccode_fold_char(left) == ccode_fold_char(right);
}

static int ccode_name_equals(const char *left, const char *right) {
  size_t i = 0;

  if (left == NULL || right == NULL) {
    return 0;
  }

  while (left[i] != '\0' && right[i] != '\0') {
    if (!ccode_char_match(left[i], right[i])) {
      return 0;
    }
    ++i;
  }

  return left[i] == '\0' && right[i] == '\0';
}

static int ccode_contains_normalized(const char *haystack, const char *needle) {
  size_t start;
  size_t haystack_length;
  size_t needle_length;
  size_t offset;

  if (haystack == NULL || needle == NULL) {
    return 0;
  }

  haystack_length = strlen(haystack);
  needle_length = strlen(needle);
  if (needle_length == 0 || haystack_length < needle_length) {
    return 0;
  }

  for (start = 0; start + needle_length <= haystack_length; ++start) {
    int matched = 1;

    for (offset = 0; offset < needle_length; ++offset) {
      if (!ccode_char_match(haystack[start + offset], needle[offset])) {
        matched = 0;
        break;
      }
    }

    if (matched) {
      return 1;
    }
  }

  return 0;
}

static int ccode_is_name_boundary_char(char value) {
  return !isalnum((unsigned char)value);
}

static int ccode_contains_tool_name(const char *haystack, const char *needle) {
  size_t start;
  size_t haystack_length;
  size_t needle_length;
  size_t offset;

  if (haystack == NULL || needle == NULL) {
    return 0;
  }

  haystack_length = strlen(haystack);
  needle_length = strlen(needle);
  if (needle_length == 0 || haystack_length < needle_length) {
    return 0;
  }

  for (start = 0; start + needle_length <= haystack_length; ++start) {
    int matched = 1;
    char before = start > 0 ? haystack[start - 1] : ' ';
    char after = start + needle_length < haystack_length
      ? haystack[start + needle_length]
      : ' ';

    if (start > 0 && !ccode_is_name_boundary_char(before)) {
      continue;
    }

    if (start + needle_length < haystack_length && !ccode_is_name_boundary_char(after)) {
      continue;
    }

    for (offset = 0; offset < needle_length; ++offset) {
      if (!ccode_char_match(haystack[start + offset], needle[offset])) {
        matched = 0;
        break;
      }
    }

    if (matched) {
      return 1;
    }
  }

  return 0;
}

int ccode_tool_matches_name(const ccode_tool_t *tool, const char *name) {
  const char *needle = name;

  if (tool == NULL || tool->name == NULL || needle == NULL || *needle == '\0') {
    return 0;
  }

  if (strncmp(needle, "tool:", 5) == 0) {
    needle += 5;
  }

  while (*needle == ' ' || *needle == '\t') {
    needle++;
  }

  return ccode_name_equals(tool->name, needle);
}

const ccode_tool_t *ccode_find_tool_by_name(const char *name) {
  return ccode_find_tool(name);
}

const ccode_tool_t *ccode_find_tool_mentioned(const char *text) {
  size_t count;
  size_t i;
  const ccode_tool_t *tools = ccode_tool_registry(&count);

  if (text == NULL || *text == '\0') {
    return NULL;
  }

  for (i = 0; i < count; ++i) {
    if (ccode_contains_normalized(text, "tool:") &&
        ccode_contains_normalized(text, tools[i].name)) {
      return &tools[i];
    }

    if (ccode_contains_tool_name(text, tools[i].name)) {
      return &tools[i];
    }
  }

  return NULL;
}
