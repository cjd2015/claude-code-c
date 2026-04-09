#include "ccode/query.h"

#include "ccode/utils/stddefs.h"

static char *ccode_duplicate_text(const char *text) {
  size_t length;
  char *copy;

  if (text == NULL) {
    return NULL;
  }

  length = strlen(text);
  copy = (char *)malloc(length + 1);
  if (copy == NULL) {
    return NULL;
  }

  memcpy(copy, text, length + 1);
  return copy;
}

static char *ccode_duplicate_range(const char *start, size_t length) {
  char *copy = (char *)malloc(length + 1);

  if (copy == NULL) {
    return NULL;
  }

  memcpy(copy, start, length);
  copy[length] = '\0';
  return copy;
}

static char ccode_fold_char(char value) {
  return (char)tolower((unsigned char)value);
}

static int ccode_contains_pattern(const char *text, const char *pattern) {
  size_t start;
  size_t text_length;
  size_t pattern_length;
  size_t offset;

  if (text == NULL || pattern == NULL) {
    return 0;
  }

  text_length = strlen(text);
  pattern_length = strlen(pattern);
  if (pattern_length == 0 || text_length < pattern_length) {
    return 0;
  }

  for (start = 0; start + pattern_length <= text_length; ++start) {
    int matched = 1;

    for (offset = 0; offset < pattern_length; ++offset) {
      if (ccode_fold_char(text[start + offset]) != ccode_fold_char(pattern[offset])) {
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

static int ccode_contains_any(const char *text, const char **patterns, size_t pattern_count) {
  size_t i;

  for (i = 0; i < pattern_count; ++i) {
    if (ccode_contains_pattern(text, patterns[i])) {
      return 1;
    }
  }

  return 0;
}

static const char *ccode_find_line_after_prefix(const char *text, const char *prefix) {
  const char *cursor = text;
  size_t prefix_length = strlen(prefix);

  if (text == NULL || prefix == NULL) {
    return NULL;
  }

  while (cursor != NULL && *cursor != '\0') {
    if (strncmp(cursor, prefix, prefix_length) == 0) {
      return cursor + prefix_length;
    }
    cursor = strchr(cursor, '\n');
    if (cursor != NULL) {
      cursor += 1;
    }
  }

  return NULL;
}

static char *ccode_extract_result_reference(
  const char *tool_name,
  const char *tool_output,
  size_t index
) {
  char prefix[32];
  const char *line;
  const char *next_line;
  char *copy;

  if (tool_name == NULL || tool_output == NULL || *tool_output == '\0' || index == 0) {
    return NULL;
  }

  snprintf(prefix, sizeof(prefix), "[%zu] ", index);
  line = ccode_find_line_after_prefix(tool_output, prefix);
  if (line == NULL) {
    return NULL;
  }

  if (strcmp(tool_name, "glob") == 0) {
    const char *end = strchr(line, '\n');
    if (end == NULL) {
      end = line + strlen(line);
    }
    return ccode_duplicate_range(line, (size_t)(end - line));
  }

  if (strcmp(tool_name, "grep") == 0) {
    const char *cursor = line;
    const char *end = strchr(line, '\n');
    if (end == NULL) {
      end = line + strlen(line);
    }
    while (cursor < end) {
      if (*cursor == ':') {
        const char *digits = cursor + 1;
        while (digits < end && isdigit((unsigned char)*digits)) {
          digits++;
        }
        if (digits > cursor + 1 && digits < end && *digits == ':') {
          return ccode_duplicate_range(line, (size_t)(cursor - line));
        }
      }
      cursor++;
    }
    return ccode_duplicate_range(line, (size_t)(end - line));
  }

  if (strcmp(tool_name, "web-search") == 0) {
    next_line = strchr(line, '\n');
    if (next_line == NULL) {
      return NULL;
    }
    next_line += 1;
    while (*next_line == '\n' || *next_line == '\r') {
      next_line++;
    }
    {
      const char *end = strchr(next_line, '\n');
      if (end == NULL) {
        end = next_line + strlen(next_line);
      }
      return ccode_duplicate_range(next_line, (size_t)(end - next_line));
    }
  }

  if (strcmp(tool_name, "file-read") == 0) {
    copy = ccode_duplicate_text(tool_output);
    if (copy != NULL) {
      char *path_marker = strstr(copy, "path=");
      if (path_marker != NULL) {
        path_marker += 5;
        {
          char *line_end = strchr(path_marker, '\n');
          if (line_end != NULL) {
            *line_end = '\0';
          }
        }
        return ccode_duplicate_text(path_marker);
      }
      free(copy);
    }
  }

  return NULL;
}

static char *ccode_extract_result_summary(
  const char *tool_name,
  const char *tool_output,
  size_t index
) {
  char prefix[32];
  const char *line;
  const char *next_line;
  const char *end;
  char *reference;

  if (tool_name == NULL || tool_output == NULL || *tool_output == '\0' || index == 0) {
    return NULL;
  }

  snprintf(prefix, sizeof(prefix), "[%zu] ", index);
  line = ccode_find_line_after_prefix(tool_output, prefix);
  if (line == NULL) {
    return NULL;
  }

  end = strchr(line, '\n');
  if (end == NULL) {
    end = line + strlen(line);
  }

  if (strcmp(tool_name, "web-search") == 0) {
    next_line = strchr(line, '\n');
    if (next_line != NULL) {
      next_line += 1;
      while (*next_line == '\n' || *next_line == '\r') {
        next_line++;
      }
    }

    reference = ccode_duplicate_range(line, (size_t)(end - line));
    if (reference == NULL) {
      return NULL;
    }

    if (next_line != NULL && *next_line != '\0') {
      const char *link_end = strchr(next_line, '\n');
      size_t needed;
      char *combined;

      if (link_end == NULL) {
        link_end = next_line + strlen(next_line);
      }

      needed = strlen(reference) + (size_t)(link_end - next_line) + 4;
      combined = (char *)malloc(needed);
      if (combined == NULL) {
        free(reference);
        return NULL;
      }

      snprintf(combined, needed, "%s -> %.*s", reference, (int)(link_end - next_line), next_line);
      free(reference);
      return combined;
    }

    return reference;
  }

  return ccode_duplicate_range(line, (size_t)(end - line));
}

static size_t ccode_parse_result_index(const char *prompt) {
  static const struct {
    const char *pattern;
    size_t index;
  } k_named_ordinals[] = {
    {"first", 1},
    {"second", 2},
    {"third", 3},
    {"fourth", 4},
    {"fifth", 5},
  };
  size_t i;
  const char *cursor;

  if (prompt == NULL) {
    return 1;
  }

  for (i = 0; i < sizeof(k_named_ordinals) / sizeof(k_named_ordinals[0]); ++i) {
    if (ccode_contains_pattern(prompt, k_named_ordinals[i].pattern)) {
      return k_named_ordinals[i].index;
    }
  }

  cursor = prompt;
  while (*cursor != '\0') {
    if (isdigit((unsigned char)*cursor)) {
      return (size_t)strtoul(cursor, NULL, 10);
    }
    cursor++;
  }

  return 1;
}

static int ccode_is_followup_prompt(const char *prompt) {
  static const char *k_followup_patterns[] = {
    "what did you just",
    "what did you find",
    "what happened",
    "what was the result",
    "summarize that",
    "summarize the last",
    "what did the last tool",
    "what was the last result"
  };

  return ccode_contains_any(prompt, k_followup_patterns, sizeof(k_followup_patterns) / sizeof(k_followup_patterns[0]));
}

static int ccode_is_result_open_followup(const char *prompt) {
  static const char *k_patterns[] = {
    "read the ",
    "open the ",
    "inspect the ",
    "fetch the "
  };

  return ccode_contains_any(prompt, k_patterns, sizeof(k_patterns) / sizeof(k_patterns[0]));
}

static int ccode_is_result_summary_followup(const char *prompt) {
  static const char *k_patterns[] = {
    "what is the ",
    "show the ",
    "summarize the ",
    "tell me the "
  };

  return ccode_contains_any(prompt, k_patterns, sizeof(k_patterns) / sizeof(k_patterns[0])) &&
         ccode_contains_pattern(prompt, "result");
}

static const char *ccode_find_pattern_location(const char *text, const char *pattern) {
  size_t start;
  size_t text_length;
  size_t pattern_length;
  size_t offset;

  if (text == NULL || pattern == NULL) {
    return NULL;
  }

  text_length = strlen(text);
  pattern_length = strlen(pattern);
  if (pattern_length == 0 || text_length < pattern_length) {
    return NULL;
  }

  for (start = 0; start + pattern_length <= text_length; ++start) {
    int matched = 1;

    for (offset = 0; offset < pattern_length; ++offset) {
      if (ccode_fold_char(text[start + offset]) != ccode_fold_char(pattern[offset])) {
        matched = 0;
        break;
      }
    }

    if (matched) {
      return text + start;
    }
  }

  return NULL;
}

static char *ccode_trimmed_copy(const char *text) {
  const char *start = text;
  const char *end;
  size_t length;
  char *copy;

  if (text == NULL) {
    return NULL;
  }

  while (*start != '\0' && isspace((unsigned char)*start)) {
    start++;
  }

  end = start + strlen(start);
  while (end > start && isspace((unsigned char)*(end - 1))) {
    end--;
  }

  if (end > start && ((*start == '"' && *(end - 1) == '"') || (*start == '\'' && *(end - 1) == '\''))) {
    start++;
    end--;
  }

  length = (size_t)(end - start);
  copy = (char *)malloc(length + 1);
  if (copy == NULL) {
    return NULL;
  }

  memcpy(copy, start, length);
  copy[length] = '\0';
  return copy;
}

static char *ccode_extract_after_phrase(const char *text, const char **phrases, size_t phrase_count) {
  size_t i;

  for (i = 0; i < phrase_count; ++i) {
    const char *location = ccode_find_pattern_location(text, phrases[i]);
    if (location != NULL) {
      return ccode_trimmed_copy(location + strlen(phrases[i]));
    }
  }

  return NULL;
}

static char *ccode_extract_url(const char *text) {
  const char *start;
  const char *end;
  char *raw;
  char *trimmed;

  if (text == NULL) {
    return NULL;
  }

  start = strstr(text, "https://");
  if (start == NULL) {
    start = strstr(text, "http://");
  }
  if (start == NULL) {
    return NULL;
  }

  end = start;
  while (*end != '\0' && !isspace((unsigned char)*end)) {
    end++;
  }

  raw = ccode_duplicate_range(start, (size_t)(end - start));
  if (raw == NULL) {
    return NULL;
  }

  trimmed = ccode_trimmed_copy(raw);
  free(raw);
  return trimmed;
}

static char *ccode_build_extension_glob(const char *extension_text) {
  char *extension = ccode_trimmed_copy(extension_text);
  char *result;
  size_t extension_length;

  if (extension == NULL || *extension == '\0') {
    free(extension);
    return NULL;
  }

  extension_length = strlen(extension);
  if (extension[0] == '*') {
    return extension;
  }

  result = (char *)malloc(extension_length + 3);
  if (result == NULL) {
    free(extension);
    return NULL;
  }

  if (extension[0] == '.') {
    snprintf(result, extension_length + 3, "*%s", extension);
  } else {
    snprintf(result, extension_length + 3, "*.%s", extension);
  }

  free(extension);
  return result;
}

static char *ccode_extract_glob_pattern(const char *prompt) {
  static const char *k_glob_phrases[] = {"glob ", "find files matching ", "list files matching "};
  static const char *k_ending_phrases[] = {"find files ending in ", "list files ending in "};
  char *pattern;
  char *extension;

  pattern = ccode_extract_after_phrase(prompt, k_glob_phrases, sizeof(k_glob_phrases) / sizeof(k_glob_phrases[0]));
  if (pattern != NULL && *pattern != '\0') {
    return pattern;
  }
  free(pattern);

  extension = ccode_extract_after_phrase(prompt, k_ending_phrases, sizeof(k_ending_phrases) / sizeof(k_ending_phrases[0]));
  if (extension == NULL) {
    return NULL;
  }

  pattern = ccode_build_extension_glob(extension);
  free(extension);
  return pattern;
}

static char *ccode_extract_tool_payload(const ccode_tool_t *tool, const char *prompt) {
  static const char *k_read_phrases[] = {"read file ", "open file ", "inspect file "};
  static const char *k_grep_phrases[] = {"search code for ", "search in files for ", "find text ", "find string ", "grep "};
  static const char *k_web_search_phrases[] = {"search web for ", "search for ", "browse ", "web search "};
  static const char *k_write_file_phrases[] = {"write file ", "create file ", "save file ", "overwrite file "};
  char *head = NULL;
  char *tail = NULL;
  char *path = NULL;
  char *content = NULL;
  char *search = NULL;
  char *replace = NULL;
  char *result = NULL;
  size_t needed;
  const char *location;

  if (tool == NULL || prompt == NULL) {
    return NULL;
  }

  if (ccode_tool_matches_name(tool, "file-read")) {
    return ccode_extract_after_phrase(prompt, k_read_phrases, sizeof(k_read_phrases) / sizeof(k_read_phrases[0]));
  }

  if (ccode_tool_matches_name(tool, "glob")) {
    return ccode_extract_glob_pattern(prompt);
  }

  if (ccode_tool_matches_name(tool, "grep")) {
    return ccode_extract_after_phrase(prompt, k_grep_phrases, sizeof(k_grep_phrases) / sizeof(k_grep_phrases[0]));
  }

  if (ccode_tool_matches_name(tool, "web-search")) {
    return ccode_extract_after_phrase(prompt, k_web_search_phrases, sizeof(k_web_search_phrases) / sizeof(k_web_search_phrases[0]));
  }

  if (ccode_tool_matches_name(tool, "web-fetch")) {
    return ccode_extract_url(prompt);
  }

  if (ccode_tool_matches_name(tool, "file-write")) {
    size_t separator_length = 0;

    head = ccode_extract_after_phrase(prompt, k_write_file_phrases, sizeof(k_write_file_phrases) / sizeof(k_write_file_phrases[0]));
    if (head == NULL) {
      return NULL;
    }

    location = ccode_find_pattern_location(head, " with ");
    if (location == NULL) {
      location = ccode_find_pattern_location(head, " content ");
      separator_length = 9;
    } else {
      separator_length = 6;
    }
    if (location == NULL) {
      free(head);
      return NULL;
    }

    path = ccode_trimmed_copy(head);
    content = ccode_trimmed_copy(location + separator_length);
    if (path == NULL || content == NULL) {
      free(head);
      free(path);
      free(content);
      return NULL;
    }

    path[location - head] = '\0';
    {
      char *trimmed_path = ccode_trimmed_copy(path);
      free(path);
      path = trimmed_path;
    }

    needed = strlen(path) + strlen(content) + 6;
    result = (char *)malloc(needed);
    if (result != NULL) {
      snprintf(result, needed, "%s ::: %s", path, content);
    }

    free(head);
    free(path);
    free(content);
    return result;
  }

  if (ccode_tool_matches_name(tool, "file-edit")) {
    location = ccode_find_pattern_location(prompt, "replace ");
    if (location == NULL) {
      return NULL;
    }

    head = ccode_trimmed_copy(location + 8);
    if (head == NULL) {
      return NULL;
    }

    location = ccode_find_pattern_location(head, " with ");
    if (location == NULL) {
      free(head);
      return NULL;
    }

    search = ccode_trimmed_copy(head);
    if (search == NULL) {
      free(head);
      return NULL;
    }
    search[location - head] = '\0';
    {
      char *trimmed_search = ccode_trimmed_copy(search);
      free(search);
      search = trimmed_search;
    }

    tail = ccode_trimmed_copy(location + 6);
    free(head);
    if (tail == NULL) {
      free(search);
      return NULL;
    }

    location = ccode_find_pattern_location(tail, " in ");
    if (location == NULL) {
      free(search);
      free(tail);
      return NULL;
    }

    replace = ccode_trimmed_copy(tail);
    if (replace == NULL) {
      free(search);
      free(tail);
      return NULL;
    }
    replace[location - tail] = '\0';
    {
      char *trimmed_replace = ccode_trimmed_copy(replace);
      free(replace);
      replace = trimmed_replace;
    }
    path = ccode_trimmed_copy(location + 4);
    free(tail);

    if (replace == NULL || path == NULL) {
      free(search);
      free(replace);
      free(path);
      return NULL;
    }

    needed = strlen(path) + strlen(search) + strlen(replace) + 11;
    result = (char *)malloc(needed);
    if (result != NULL) {
      snprintf(result, needed, "%s ::: %s ::: %s", path, search, replace);
    }

    free(search);
    free(replace);
    free(path);
    return result;
  }

  return NULL;
}

static int ccode_should_auto_execute(const ccode_tool_t *tool, const char *payload) {
  if (tool == NULL || payload == NULL || *payload == '\0') {
    return 0;
  }

  if (ccode_tool_matches_name(tool, "file-read") ||
      ccode_tool_matches_name(tool, "glob") ||
      ccode_tool_matches_name(tool, "grep") ||
      ccode_tool_matches_name(tool, "web-search") ||
      ccode_tool_matches_name(tool, "web-fetch") ||
      ccode_tool_matches_name(tool, "file-write") ||
      ccode_tool_matches_name(tool, "file-edit")) {
    return 1;
  }

  return 0;
}

static const ccode_tool_t *ccode_guess_tool(const char *prompt) {
  static const char *k_web_patterns[] = {"web", "search", "browse"};
  static const char *k_read_patterns[] = {"read file", "open file", "inspect file"};
  static const char *k_write_patterns[] = {"write file", "create file", "new file", "save file", "overwrite file"};
  static const char *k_glob_patterns[] = {"find files", "list files", "glob", "which files"};
  static const char *k_grep_patterns[] = {"grep", "search code", "find text", "find string", "search in files"};
  static const char *k_edit_patterns[] = {"edit", "patch", "replace"};
  static const char *k_shell_patterns[] = {"bash", "shell", "powershell", "command"};
  const ccode_tool_t *mentioned_tool;

  mentioned_tool = ccode_find_tool_mentioned(prompt);
  if (mentioned_tool != NULL) {
    return mentioned_tool;
  }

  if (ccode_contains_any(prompt, k_read_patterns, sizeof(k_read_patterns) / sizeof(k_read_patterns[0]))) {
    return ccode_find_tool_by_name("file-read");
  }

  if (ccode_contains_any(prompt, k_write_patterns, sizeof(k_write_patterns) / sizeof(k_write_patterns[0]))) {
    return ccode_find_tool_by_name("file-write");
  }

  if (ccode_contains_any(prompt, k_glob_patterns, sizeof(k_glob_patterns) / sizeof(k_glob_patterns[0]))) {
    return ccode_find_tool_by_name("glob");
  }

  if (ccode_contains_any(prompt, k_grep_patterns, sizeof(k_grep_patterns) / sizeof(k_grep_patterns[0]))) {
    return ccode_find_tool_by_name("grep");
  }

  if (ccode_contains_any(prompt, k_web_patterns, sizeof(k_web_patterns) / sizeof(k_web_patterns[0]))) {
    return ccode_find_tool_by_name("web-search");
  }

  if (ccode_contains_any(prompt, k_edit_patterns, sizeof(k_edit_patterns) / sizeof(k_edit_patterns[0]))) {
    return ccode_find_tool_by_name("file-edit");
  }

  if (ccode_contains_any(prompt, k_shell_patterns, sizeof(k_shell_patterns) / sizeof(k_shell_patterns[0]))) {
    return ccode_find_tool_by_name("bash");
  }

  return NULL;
}

static const char *ccode_tool_payload_placeholder(const ccode_tool_t *tool) {
  if (tool == NULL) {
    return "";
  }

  if (ccode_tool_matches_name(tool, "file-read")) {
    return "<path>";
  }

  if (ccode_tool_matches_name(tool, "file-write")) {
    return "<path> ::: <content>";
  }

  if (ccode_tool_matches_name(tool, "file-edit")) {
    return "<path> ::: <search> ::: <replace>";
  }

  if (ccode_tool_matches_name(tool, "web-search")) {
    return "<query>";
  }

  if (ccode_tool_matches_name(tool, "web-fetch")) {
    return "<url>";
  }

  if (ccode_tool_matches_name(tool, "glob")) {
    return "<pattern>";
  }

  if (ccode_tool_matches_name(tool, "grep")) {
    return "<text>";
  }

  if (ccode_tool_matches_name(tool, "bash") || ccode_tool_matches_name(tool, "powershell")) {
    return "<command>";
  }

  return "<payload>";
}

const char *ccode_query_action_name(ccode_query_action_t action) {
  switch (action) {
    case CCODE_QUERY_ACTION_REPLY:
      return "reply";
    case CCODE_QUERY_ACTION_SUGGEST_TOOL:
      return "suggest-tool";
    default:
      return "unknown";
  }
}

void ccode_query_result_dispose(ccode_query_result_t *result) {
  if (result == NULL) {
    return;
  }

  free(result->assistant_text);
  result->assistant_text = NULL;
  free(result->tool_payload);
  result->tool_payload = NULL;
  result->selected_tool = NULL;
  result->action = CCODE_QUERY_ACTION_REPLY;
  result->should_auto_execute = 0;
  result->should_query_provider = 0;
}

int ccode_query_run(
  const ccode_query_request_t *request,
  ccode_query_result_t *result
) {
  const ccode_tool_t *tool;
  const ccode_tool_t *followup_tool;
  char *result_reference;
  char *result_summary;
  size_t result_index;
  char buffer[768];
  int written;

  if (request == NULL || result == NULL || request->prompt == NULL || *request->prompt == '\0') {
    return 1;
  }

  memset(result, 0, sizeof(*result));

  if (ccode_is_followup_prompt(request->prompt) &&
      request->last_assistant_message != NULL &&
      *request->last_assistant_message != '\0') {
    result->action = CCODE_QUERY_ACTION_REPLY;
    result->assistant_text = ccode_duplicate_text(request->last_assistant_message);
    return result->assistant_text != NULL ? 0 : 1;
  }

  result_index = ccode_parse_result_index(request->prompt);

  if (ccode_is_result_summary_followup(request->prompt) &&
      request->last_tool_name != NULL &&
      *request->last_tool_name != '\0' &&
      request->last_tool_output != NULL &&
      *request->last_tool_output != '\0') {
    result_summary = ccode_extract_result_summary(
      request->last_tool_name,
      request->last_tool_output,
      result_index
    );

    if (result_summary != NULL) {
      result->action = CCODE_QUERY_ACTION_REPLY;
      written = snprintf(
        buffer,
        sizeof(buffer),
        "Result %zu from the previous %s output: %s",
        result_index,
        request->last_tool_name,
        result_summary
      );
      free(result_summary);
      if (written < 0) {
        return 1;
      }
      result->assistant_text = ccode_duplicate_text(buffer);
      return result->assistant_text != NULL ? 0 : 1;
    }
  }

  if (ccode_is_result_open_followup(request->prompt) &&
      request->last_tool_name != NULL &&
      *request->last_tool_name != '\0' &&
      request->last_tool_output != NULL &&
      *request->last_tool_output != '\0') {
    result_reference = ccode_extract_result_reference(
      request->last_tool_name,
      request->last_tool_output,
      result_index
    );

    if (result_reference != NULL) {
      followup_tool = NULL;
      if (strcmp(request->last_tool_name, "glob") == 0 ||
          strcmp(request->last_tool_name, "grep") == 0 ||
          strcmp(request->last_tool_name, "file-read") == 0) {
        followup_tool = ccode_find_tool_by_name("file-read");
      } else if (strcmp(request->last_tool_name, "web-search") == 0) {
        followup_tool = ccode_find_tool_by_name("web-fetch");
      }

      if (followup_tool != NULL) {
        result->selected_tool = followup_tool;
      result->action = CCODE_QUERY_ACTION_SUGGEST_TOOL;
      result->tool_payload = result_reference;
      result->should_auto_execute = ccode_should_auto_execute(followup_tool, result->tool_payload);
      result->should_query_provider = 0;
      written = snprintf(
          buffer,
          sizeof(buffer),
          "Continuing from result %zu of the previous %s output. Run: invoke-tool %s %s%s",
          result_index,
          request->last_tool_name,
          followup_tool->name,
          result->tool_payload,
          result->should_auto_execute ? " Auto-execution planned." : ""
        );
        if (written < 0) {
          free(result->tool_payload);
          result->tool_payload = NULL;
          return 1;
        }
        result->assistant_text = ccode_duplicate_text(buffer);
        if (result->assistant_text == NULL) {
          free(result->tool_payload);
          result->tool_payload = NULL;
          return 1;
        }
        return 0;
      }

      free(result_reference);
    }
  }

  tool = ccode_guess_tool(request->prompt);
  result->selected_tool = tool;
  result->action = tool != NULL
    ? CCODE_QUERY_ACTION_SUGGEST_TOOL
    : CCODE_QUERY_ACTION_REPLY;
  result->tool_payload = ccode_extract_tool_payload(tool, request->prompt);
  result->should_auto_execute = ccode_should_auto_execute(tool, result->tool_payload);
  result->should_query_provider = tool == NULL;

  if (tool != NULL) {
    written = snprintf(
      buffer,
      sizeof(buffer),
      "Planned next action: consider tool '%s' from %s. Session=%s date=%s cwd=%s git=%s claude_md=%s transcript_before=%zu commands=%zu tools=%zu.",
      tool->name,
      tool->source_module,
      request->session_id != NULL ? request->session_id : "",
      request->current_date != NULL ? request->current_date : "",
      request->cwd != NULL ? request->cwd : "",
      request->is_git_repo ? "yes" : "no",
      request->has_claude_md ? request->claude_md_path : "(not found)",
      request->transcript_message_count,
      request->command_count,
      request->tool_count
    );
    if (written >= 0 && tool != NULL && (size_t)written < sizeof(buffer)) {
      written += snprintf(
        buffer + written,
        sizeof(buffer) - (size_t)written,
        " Run: invoke-tool %s %s",
        tool->name,
        result->tool_payload != NULL ? result->tool_payload : ccode_tool_payload_placeholder(tool)
      );
      if (written >= 0 && result->should_auto_execute && (size_t)written < sizeof(buffer)) {
        written += snprintf(
          buffer + written,
          sizeof(buffer) - (size_t)written,
          " Auto-execution planned."
        );
      }
    }
  } else {
    written = snprintf(
      buffer,
      sizeof(buffer),
      "No concrete tool selected yet. Session=%s date=%s cwd=%s git=%s claude_md=%s transcript_before=%zu commands=%zu tools=%zu. Next migration target remains src/query.ts orchestration.",
      request->session_id != NULL ? request->session_id : "",
      request->current_date != NULL ? request->current_date : "",
      request->cwd != NULL ? request->cwd : "",
      request->is_git_repo ? "yes" : "no",
      request->has_claude_md ? request->claude_md_path : "(not found)",
      request->transcript_message_count,
      request->command_count,
      request->tool_count
    );
  }

  if (written < 0) {
    return 1;
  }

  result->assistant_text = ccode_duplicate_text(buffer);
  if (result->assistant_text == NULL) {
    return 1;
  }

  return 0;
}
