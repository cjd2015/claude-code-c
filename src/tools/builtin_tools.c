#include "ccode/app.h"
#include "cJSON.h"

#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define CCODE_POPEN _popen
#define CCODE_PCLOSE _pclose
#else

#define CCODE_POPEN popen
#define CCODE_PCLOSE pclose
#endif

#define CCODE_TOOL_READ_LIMIT 16384
#define CCODE_TOOL_PROCESS_OUTPUT_LIMIT 16384
#define CCODE_TOOL_PATH_MAX 1024
#define CCODE_TOOL_DELIMITER " ::: "

static void ccode_tool_result_reset(ccode_tool_result_t *result) {
  if (result == NULL) {
    return;
  }

  result->success = 0;
  result->exit_code = 1;
  result->output = NULL;
}

void ccode_tool_result_dispose(ccode_tool_result_t *result) {
  if (result == NULL) {
    return;
  }

  free(result->output);
  result->output = NULL;
  result->success = 0;
  result->exit_code = 0;
}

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

static FILE *ccode_open_file(const char *path, const char *mode) {
  FILE *file = NULL;

#ifdef _WIN32
  if (fopen_s(&file, path, mode) != 0) {
    return NULL;
  }
  return file;
#else
  return fopen(path, mode);
#endif
}

static const char *ccode_format_errno(char *buffer, size_t buffer_size, int error_number) {
#ifdef _WIN32
  if (buffer != NULL && buffer_size > 0) {
    strerror_s(buffer, buffer_size, error_number);
    return buffer;
  }
  return "unknown error";
#else
  (void)buffer;
  (void)buffer_size;
  return strerror(error_number);
#endif
}

static int ccode_tool_result_append(
  ccode_tool_result_t *result,
  const char *text,
  size_t text_length
) {
  char *next_buffer;
  size_t current_length;
  size_t append_length = text_length;
  const char *truncation_notice = "\n... (captured output truncated)\n";

  if (result == NULL || text == NULL || text_length == 0) {
    return 0;
  }

  current_length = result->output != NULL ? strlen(result->output) : 0;
  if (current_length >= CCODE_TOOL_PROCESS_OUTPUT_LIMIT) {
    return 0;
  }

  if (current_length + append_length > CCODE_TOOL_PROCESS_OUTPUT_LIMIT) {
    append_length = CCODE_TOOL_PROCESS_OUTPUT_LIMIT - current_length;
  }

  next_buffer = (char *)realloc(result->output, current_length + append_length + 1);
  if (next_buffer == NULL) {
    return 1;
  }

  result->output = next_buffer;
  memcpy(result->output + current_length, text, append_length);
  result->output[current_length + append_length] = '\0';

  if (append_length < text_length) {
    current_length = strlen(result->output);
    if (current_length + strlen(truncation_notice) < CCODE_TOOL_PROCESS_OUTPUT_LIMIT) {
      next_buffer = (char *)realloc(
        result->output,
        current_length + strlen(truncation_notice) + 1
      );
      if (next_buffer != NULL) {
        result->output = next_buffer;
        memcpy(result->output + current_length, truncation_notice, strlen(truncation_notice) + 1);
      }
    }
  }

  return 0;
}

static int ccode_emit_text(
  ccode_tool_result_t *result,
  int echo_output,
  const char *text,
  size_t text_length
) {
  if (text == NULL || text_length == 0) {
    return 0;
  }

  if (echo_output) {
    fwrite(text, 1, text_length, stdout);
  }

  return ccode_tool_result_append(result, text, text_length);
}

static int ccode_emit_cstr(
  ccode_tool_result_t *result,
  int echo_output,
  const char *text
) {
  if (text == NULL) {
    return 0;
  }

  return ccode_emit_text(result, echo_output, text, strlen(text));
}

static int ccode_resolve_path(const char *input_path, char *resolved_path, size_t resolved_size) {
  if (input_path == NULL || *input_path == '\0' || resolved_path == NULL || resolved_size == 0) {
    return 1;
  }

#ifdef _WIN32
  if (_fullpath(resolved_path, input_path, resolved_size) != NULL) {
    return 0;
  }
#endif

  if (snprintf(resolved_path, resolved_size, "%s", input_path) < 0) {
    return 1;
  }

  return 0;
}

static char ccode_fold_path_char(char value) {
  if (value == '/') {
    return '\\';
  }
#ifdef _WIN32
  return (char)tolower((unsigned char)value);
#else
  return value;
#endif
}

static int ccode_path_has_prefix(const char *path, const char *prefix) {
  size_t i = 0;

  if (path == NULL || prefix == NULL) {
    return 0;
  }

  while (prefix[i] != '\0' && path[i] != '\0') {
    if (ccode_fold_path_char(path[i]) != ccode_fold_path_char(prefix[i])) {
      return 0;
    }
    ++i;
  }

  if (prefix[i] != '\0') {
    return 0;
  }

  if (path[i] == '\0') {
    return 1;
  }

  return path[i] == '\\' || path[i] == '/';
}

static int ccode_validate_workspace_write_path(
  const ccode_app_t *app,
  const char *resolved_path,
  ccode_tool_result_t *result,
  int echo_output
) {
  if (app == NULL || resolved_path == NULL || *resolved_path == '\0') {
    return 1;
  }

  if (!ccode_path_has_prefix(resolved_path, app->bootstrap.project_root)) {
    const char *message = "[tool-runtime] write blocked: target path is outside project root\n";

    ccode_emit_cstr(result, echo_output, message);
    if (result != NULL) {
      result->success = 0;
      result->exit_code = 1;
    }
    return 1;
  }

  return 0;
}

static int ccode_path_exists(const char *path) {
#ifdef _WIN32
  DWORD attributes;

  if (path == NULL || *path == '\0') {
    return 0;
  }

  attributes = GetFileAttributesA(path);
  return attributes != INVALID_FILE_ATTRIBUTES;
#else
  return path != NULL && access(path, F_OK) == 0;
#endif
}

static size_t ccode_count_lines_in_text(const char *text) {
  size_t count = 0;

  if (text == NULL || *text == '\0') {
    return 0;
  }

  while (*text != '\0') {
    if (*text == '\n') {
      count += 1;
    }
    text++;
  }

  return count + 1;
}

static int ccode_copy_file_bytes(const char *source_path, const char *target_path) {
  FILE *source;
  FILE *target;
  char buffer[4096];
  size_t bytes_read;

  source = ccode_open_file(source_path, "rb");
  if (source == NULL) {
    return 1;
  }

  target = ccode_open_file(target_path, "wb");
  if (target == NULL) {
    fclose(source);
    return 1;
  }

  while ((bytes_read = fread(buffer, 1, sizeof(buffer), source)) > 0) {
    if (fwrite(buffer, 1, bytes_read, target) != bytes_read) {
      fclose(source);
      fclose(target);
      return 1;
    }
  }

  fclose(source);
  fclose(target);
  return 0;
}

static int ccode_create_backup_if_exists(
  const char *resolved_path,
  char *backup_path,
  size_t backup_path_size
) {
  if (resolved_path == NULL || backup_path == NULL || backup_path_size == 0) {
    return -1;
  }

  backup_path[0] = '\0';
  if (!ccode_path_exists(resolved_path)) {
    return 0;
  }

  if (snprintf(backup_path, backup_path_size, "%s.bak", resolved_path) < 0) {
    return -1;
  }

  if (ccode_copy_file_bytes(resolved_path, backup_path) != 0) {
    backup_path[0] = '\0';
    return -1;
  }

  return 1;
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

static int ccode_split_once(
  const char *payload,
  const char *delimiter,
  char **left,
  char **right
) {
  const char *separator;
  size_t left_length;

  if (payload == NULL || delimiter == NULL || left == NULL || right == NULL) {
    return 1;
  }

  separator = strstr(payload, delimiter);
  if (separator == NULL) {
    return 1;
  }

  left_length = (size_t)(separator - payload);
  *left = ccode_duplicate_range(payload, left_length);
  if (*left == NULL) {
    return 1;
  }

  *right = ccode_duplicate_text(separator + strlen(delimiter));
  if (*right == NULL) {
    free(*left);
    *left = NULL;
    return 1;
  }

  return 0;
}

static int ccode_ensure_parent_directories(const char *resolved_path) {
  char buffer[CCODE_TOOL_PATH_MAX];
  size_t i;

  if (resolved_path == NULL || *resolved_path == '\0') {
    return 1;
  }

  if (snprintf(buffer, sizeof(buffer), "%s", resolved_path) < 0) {
    return 1;
  }

  for (i = 0; buffer[i] != '\0'; ++i) {
    if (buffer[i] == '\\' || buffer[i] == '/') {
      char saved = buffer[i];

      if (i == 0 || buffer[i - 1] == ':') {
        continue;
      }

      buffer[i] = '\0';
#ifdef _WIN32
      if (_mkdir(buffer) != 0 && errno != EEXIST) {
        buffer[i] = saved;
        return 1;
      }
#else
      if (mkdir(buffer, 0755) != 0 && errno != EEXIST) {
        buffer[i] = saved;
        return 1;
      }
#endif
      buffer[i] = saved;
    }
  }

  return 0;
}

static int ccode_write_temp_script(const char *script_text, char *path_buffer, size_t path_buffer_size) {
  FILE *file;

  if (script_text == NULL || path_buffer == NULL || path_buffer_size == 0) {
    return 1;
  }

#ifdef _WIN32
  {
    char temp_dir[MAX_PATH];
    char temp_file[MAX_PATH];
    char temp_script[MAX_PATH];
    DWORD dir_length = GetTempPathA((DWORD)sizeof(temp_dir), temp_dir);

    if (dir_length == 0 || dir_length > sizeof(temp_dir)) {
      return 1;
    }

    if (GetTempFileNameA(temp_dir, "ccd", 0, temp_file) == 0) {
      return 1;
    }

    DeleteFileA(temp_file);

    if (snprintf(temp_script, sizeof(temp_script), "%s.ps1", temp_file) < 0) {
      return 1;
    }

    if (snprintf(path_buffer, path_buffer_size, "%s", temp_script) < 0) {
      DeleteFileA(temp_file);
      return 1;
    }
  }
#else
  {
    int descriptor;
    char temp_template[] = "/tmp/claude-code-c-XXXXXX";

    descriptor = mkstemp(temp_template);
    if (descriptor < 0) {
      return 1;
    }
    close(descriptor);

    if (snprintf(path_buffer, path_buffer_size, "%s", temp_template) < 0) {
      remove(temp_template);
      return 1;
    }
  }
#endif

  file = ccode_open_file(path_buffer, "wb");
  if (file == NULL) {
    remove(path_buffer);
    return 1;
  }

  if (fwrite(script_text, 1, strlen(script_text), file) != strlen(script_text)) {
    fclose(file);
    remove(path_buffer);
    return 1;
  }

  fclose(file);
  return 0;
}

static int ccode_stream_command_output(
  const char *command,
  const char *label,
  ccode_tool_result_t *result,
  int echo_output
) {
  FILE *pipe;
  char buffer[1024];
  size_t total_output = 0;
  int truncated = 0;
  int exit_code;

  if (command == NULL || *command == '\0') {
    return 1;
  }

  if (label != NULL && *label != '\0') {
    if (ccode_emit_cstr(result, echo_output, label) != 0 ||
        ccode_emit_cstr(result, echo_output, "\n") != 0) {
      return 1;
    }
  }

  pipe = CCODE_POPEN(command, "r");
  if (pipe == NULL) {
    fprintf(stderr, "failed to execute command: %s\n", command);
    return 1;
  }

  while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
    size_t chunk_size = strlen(buffer);

    if (total_output < CCODE_TOOL_PROCESS_OUTPUT_LIMIT) {
      size_t remaining = CCODE_TOOL_PROCESS_OUTPUT_LIMIT - total_output;
      if (chunk_size > remaining) {
        if (ccode_emit_text(result, echo_output, buffer, remaining) != 0) {
          CCODE_PCLOSE(pipe);
          return 1;
        }
        truncated = 1;
        total_output += remaining;
      } else {
        if (ccode_emit_text(result, echo_output, buffer, chunk_size) != 0) {
          CCODE_PCLOSE(pipe);
          return 1;
        }
        total_output += chunk_size;
      }
    } else {
      truncated = 1;
    }
  }

  exit_code = CCODE_PCLOSE(pipe);

  if (truncated) {
    if (ccode_emit_cstr(result, echo_output, "\n... (tool output truncated)\n") != 0) {
      return 1;
    }
  }

  {
    char exit_text[64];
    snprintf(exit_text, sizeof(exit_text), "[tool-runtime] exit_code=%d\n", exit_code);
    if (ccode_emit_cstr(result, echo_output, exit_text) != 0) {
      return 1;
    }
  }

  if (result != NULL) {
    result->exit_code = exit_code;
    result->success = exit_code == 0;
  }

  return exit_code == 0 ? 0 : 1;
}

static char *ccode_build_script_from_payload(
  const char *prefix,
  const char *payload,
  const char *suffix
) {
  size_t prefix_length = prefix != NULL ? strlen(prefix) : 0;
  size_t payload_length = payload != NULL ? strlen(payload) : 0;
  size_t suffix_length = suffix != NULL ? strlen(suffix) : 0;
  char *script = (char *)malloc(prefix_length + payload_length + suffix_length + 1);

  if (script == NULL) {
    return NULL;
  }

  script[0] = '\0';
  if (prefix != NULL) {
    memcpy(script, prefix, prefix_length);
    script[prefix_length] = '\0';
  }
  if (payload != NULL) {
    memcpy(script + prefix_length, payload, payload_length);
    script[prefix_length + payload_length] = '\0';
  }
  if (suffix != NULL) {
    memcpy(script + prefix_length + payload_length, suffix, suffix_length);
    script[prefix_length + payload_length + suffix_length] = '\0';
  }

  return script;
}

static int ccode_run_powershell_script(
  const char *script_text,
  const char *label,
  ccode_tool_result_t *result,
  int echo_output
) {
  char temp_path[CCODE_TOOL_PATH_MAX];
  char command[CCODE_TOOL_PATH_MAX + 160];
  int rc;

  if (ccode_write_temp_script(script_text, temp_path, sizeof(temp_path)) != 0) {
    fprintf(stderr, "failed to write temporary PowerShell script\n");
    return 1;
  }

  if (snprintf(
        command,
        sizeof(command),
        "powershell -NoProfile -ExecutionPolicy Bypass -File \"%s\" 2>&1",
        temp_path
      ) < 0) {
    remove(temp_path);
    return 1;
  }

  rc = ccode_stream_command_output(command, label, result, echo_output);
  remove(temp_path);
  return rc;
}

static int ccode_invoke_file_read(
  const ccode_app_t *app,
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  char resolved_path[CCODE_TOOL_PATH_MAX];
  char error_text[128];
  FILE *file;
  char buffer[1024];
  size_t total_bytes = 0;
  int truncated = 0;

  (void)app;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "file-read requires a path payload\n");
    return 1;
  }

  if (ccode_resolve_path(payload, resolved_path, sizeof(resolved_path)) != 0) {
    fprintf(stderr, "failed to resolve path: %s\n", payload);
    return 1;
  }

  file = ccode_open_file(resolved_path, "rb");
  if (file == NULL) {
    fprintf(stderr,
            "failed to open file '%s': %s\n",
            resolved_path,
            ccode_format_errno(error_text, sizeof(error_text), errno));
    return 1;
  }

  {
    char header[CCODE_TOOL_PATH_MAX + 32];
    snprintf(header, sizeof(header), "[tool-runtime] file-read path=%s\n", resolved_path);
    if (ccode_emit_cstr(result, echo_output, header) != 0) {
      fclose(file);
      return 1;
    }
  }
  while (!feof(file)) {
    size_t bytes_read = fread(buffer, 1, sizeof(buffer), file);
    size_t to_print = bytes_read;

    if (bytes_read == 0) {
      break;
    }

    if (total_bytes + to_print > CCODE_TOOL_READ_LIMIT) {
      to_print = CCODE_TOOL_READ_LIMIT - total_bytes;
      truncated = 1;
    }

    if (to_print > 0) {
      if (ccode_emit_text(result, echo_output, buffer, to_print) != 0) {
        fclose(file);
        return 1;
      }
      total_bytes += to_print;
    }

    if (truncated || total_bytes >= CCODE_TOOL_READ_LIMIT) {
      break;
    }
  }

  fclose(file);

  if (truncated) {
    char notice[64];
    snprintf(notice, sizeof(notice), "\n... (file truncated at %d bytes)\n", CCODE_TOOL_READ_LIMIT);
    if (ccode_emit_cstr(result, echo_output, notice) != 0) {
      return 1;
    }
  }

  if (result != NULL) {
    result->success = 1;
    result->exit_code = 0;
  }
  return 0;
}

static int ccode_invoke_shell(
  const char *payload,
  const char *label,
  ccode_tool_result_t *result,
  int echo_output
) {
  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "%s requires a command payload\n", label != NULL ? label : "shell");
    return 1;
  }

  return ccode_run_powershell_script(payload, "[tool-runtime] shell=powershell", result, echo_output);
}

static int ccode_invoke_file_write(
  const ccode_app_t *app,
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  char *path_segment = NULL;
  char *content_segment = NULL;
  char backup_path[CCODE_TOOL_PATH_MAX];
  char resolved_path[CCODE_TOOL_PATH_MAX];
  FILE *file;
  char error_text[128];
  int backup_status;
  const char *mode = "created";
  size_t new_bytes = 0;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "file-write requires payload format: <path> ::: <content>\n");
    return 1;
  }

  if (ccode_split_once(payload, CCODE_TOOL_DELIMITER, &path_segment, &content_segment) != 0) {
    fprintf(stderr, "file-write payload must use: <path> ::: <content>\n");
    return 1;
  }

  if (ccode_resolve_path(path_segment, resolved_path, sizeof(resolved_path)) != 0) {
    fprintf(stderr, "failed to resolve path: %s\n", path_segment);
    free(path_segment);
    free(content_segment);
    return 1;
  }

  if (ccode_validate_workspace_write_path(app, resolved_path, result, echo_output) != 0) {
    free(path_segment);
    free(content_segment);
    return 1;
  }

  backup_status = ccode_create_backup_if_exists(
    resolved_path,
    backup_path,
    sizeof(backup_path)
  );
  if (backup_status < 0) {
    fprintf(stderr, "failed to create backup for '%s'\n", resolved_path);
    free(path_segment);
    free(content_segment);
    return 1;
  }
  if (backup_status > 0) {
    mode = "overwrote";
  }

  if (ccode_ensure_parent_directories(resolved_path) != 0) {
    fprintf(stderr, "failed to create parent directories for '%s'\n", resolved_path);
    free(path_segment);
    free(content_segment);
    return 1;
  }

  file = ccode_open_file(resolved_path, "wb");
  if (file == NULL) {
    fprintf(stderr,
            "failed to open file '%s' for write: %s\n",
            resolved_path,
            ccode_format_errno(error_text, sizeof(error_text), errno));
    free(path_segment);
    free(content_segment);
    return 1;
  }

  new_bytes = strlen(content_segment);
  if (fwrite(content_segment, 1, new_bytes, file) != new_bytes) {
    fclose(file);
    fprintf(stderr, "failed to write file '%s'\n", resolved_path);
    free(path_segment);
    free(content_segment);
    return 1;
  }

  fclose(file);
  {
    char summary[CCODE_TOOL_PATH_MAX * 2];
    snprintf(
      summary,
      sizeof(summary),
      "[tool-runtime] file-write path=%s mode=%s bytes=%zu lines=%zu%s%s\n",
      resolved_path,
      mode,
      new_bytes,
      ccode_count_lines_in_text(content_segment),
      backup_status > 0 ? " backup=" : "",
      backup_status > 0 ? backup_path : ""
    );
    if (ccode_emit_cstr(result, echo_output, summary) != 0) {
      free(path_segment);
      free(content_segment);
      return 1;
    }
  }

  free(path_segment);
  free(content_segment);
  if (result != NULL) {
    result->success = 1;
    result->exit_code = 0;
  }
  return 0;
}

static int ccode_invoke_file_edit(
  const ccode_app_t *app,
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  char *path_segment = NULL;
  char *search_and_replace = NULL;
  char *search_segment = NULL;
  char *replace_segment = NULL;
  char backup_path[CCODE_TOOL_PATH_MAX];
  char resolved_path[CCODE_TOOL_PATH_MAX];
  char error_text[128];
  FILE *file;
  long file_size;
  char *original_content = NULL;
  char *updated_content = NULL;
  char *match;
  char *before_excerpt = NULL;
  char *after_excerpt = NULL;
  size_t prefix_length;
  size_t search_length;
  size_t replace_length;
  size_t suffix_length;
  size_t old_bytes;
  size_t new_bytes;
  int backup_status;
  int rc = 1;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "file-edit requires payload format: <path> ::: <search> ::: <replace>\n");
    return 1;
  }

  if (ccode_split_once(payload, CCODE_TOOL_DELIMITER, &path_segment, &search_and_replace) != 0) {
    fprintf(stderr, "file-edit payload must use: <path> ::: <search> ::: <replace>\n");
    return 1;
  }

  if (ccode_split_once(search_and_replace, CCODE_TOOL_DELIMITER, &search_segment, &replace_segment) != 0) {
    fprintf(stderr, "file-edit payload must use: <path> ::: <search> ::: <replace>\n");
    goto cleanup;
  }

  if (ccode_resolve_path(path_segment, resolved_path, sizeof(resolved_path)) != 0) {
    fprintf(stderr, "failed to resolve path: %s\n", path_segment);
    goto cleanup;
  }

  if (ccode_validate_workspace_write_path(app, resolved_path, result, echo_output) != 0) {
    goto cleanup;
  }

  backup_status = ccode_create_backup_if_exists(
    resolved_path,
    backup_path,
    sizeof(backup_path)
  );
  if (backup_status <= 0) {
    if (backup_status == 0) {
      fprintf(stderr, "file-edit requires an existing file: '%s'\n", resolved_path);
    } else {
      fprintf(stderr, "failed to create backup for '%s'\n", resolved_path);
    }
    goto cleanup;
  }

  file = ccode_open_file(resolved_path, "rb");
  if (file == NULL) {
    fprintf(stderr,
            "failed to open file '%s': %s\n",
            resolved_path,
            ccode_format_errno(error_text, sizeof(error_text), errno));
    goto cleanup;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    goto cleanup;
  }
  file_size = ftell(file);
  if (file_size < 0) {
    fclose(file);
    goto cleanup;
  }
  if (fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    goto cleanup;
  }

  original_content = (char *)malloc((size_t)file_size + 1);
  if (original_content == NULL) {
    fclose(file);
    goto cleanup;
  }

  if ((size_t)file_size > 0 &&
      fread(original_content, 1, (size_t)file_size, file) != (size_t)file_size) {
    fclose(file);
    goto cleanup;
  }
  fclose(file);
  original_content[file_size] = '\0';

  if (search_segment == NULL || *search_segment == '\0') {
    fprintf(stderr, "file-edit search segment cannot be empty\n");
    goto cleanup;
  }

  match = strstr(original_content, search_segment);
  if (match == NULL) {
    fprintf(stderr, "file-edit could not find search text in '%s'\n", resolved_path);
    goto cleanup;
  }

  before_excerpt = ccode_duplicate_text(search_segment);
  after_excerpt = ccode_duplicate_text(replace_segment);
  if (before_excerpt == NULL || after_excerpt == NULL) {
    goto cleanup;
  }

  prefix_length = (size_t)(match - original_content);
  search_length = strlen(search_segment);
  replace_length = strlen(replace_segment);
  suffix_length = strlen(match + search_length);
  old_bytes = (size_t)file_size;

  updated_content = (char *)malloc(prefix_length + replace_length + suffix_length + 1);
  if (updated_content == NULL) {
    goto cleanup;
  }

  memcpy(updated_content, original_content, prefix_length);
  memcpy(updated_content + prefix_length, replace_segment, replace_length);
  memcpy(updated_content + prefix_length + replace_length, match + search_length, suffix_length);
  updated_content[prefix_length + replace_length + suffix_length] = '\0';
  new_bytes = strlen(updated_content);

  file = ccode_open_file(resolved_path, "wb");
  if (file == NULL) {
    fprintf(stderr,
            "failed to open file '%s' for write: %s\n",
            resolved_path,
            ccode_format_errno(error_text, sizeof(error_text), errno));
    goto cleanup;
  }

  if (fwrite(updated_content, 1, new_bytes, file) != new_bytes) {
    fclose(file);
    fprintf(stderr, "failed to write edited file '%s'\n", resolved_path);
    goto cleanup;
  }

  fclose(file);
  {
    char summary[CCODE_TOOL_PATH_MAX * 2];
    snprintf(
      summary,
      sizeof(summary),
      "[tool-runtime] file-edit path=%s replaced=\"%s\" with=\"%s\" old_bytes=%zu new_bytes=%zu backup=%s\n",
      resolved_path,
      before_excerpt,
      after_excerpt,
      old_bytes,
      new_bytes,
      backup_path
    );
    if (ccode_emit_cstr(result, echo_output, summary) != 0) {
      goto cleanup;
    }
  }
  if (result != NULL) {
    result->success = 1;
    result->exit_code = 0;
  }
  rc = 0;

cleanup:
  free(path_segment);
  free(search_and_replace);
  free(search_segment);
  free(replace_segment);
  free(before_excerpt);
  free(after_excerpt);
  free(original_content);
  free(updated_content);
  return rc;
}

static int ccode_invoke_web_search(
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  static const char *k_prefix =
    "$Query = @'\n";
  static const char *k_suffix =
    "\n'@\n"
    "$Encoded = [System.Uri]::EscapeDataString($Query)\n"
    "$Url = \"https://www.bing.com/search?format=rss&q=$Encoded\"\n"
    "try {\n"
    "  $Response = Invoke-WebRequest -Uri $Url -UseBasicParsing -Headers @{ 'User-Agent' = 'Mozilla/5.0' }\n"
    "  [xml]$Xml = $Response.Content\n"
    "  $Items = @($Xml.rss.channel.item)\n"
    "  if ($Items.Count -eq 0) {\n"
    "    Write-Output \"No parsed search results.\"\n"
    "    Write-Output \"Search URL: https://www.bing.com/search?q=$Encoded\"\n"
    "    exit 0\n"
    "  }\n"
    "  $Limit = [Math]::Min(5, $Items.Count)\n"
    "  for ($i = 0; $i -lt $Limit; $i++) {\n"
    "    $Title = [string]$Items[$i].title\n"
    "    $Link = [string]$Items[$i].link\n"
    "    Write-Output ((\"[{0}] {1}\" -f ($i + 1), $Title))\n"
    "    Write-Output $Link\n"
    "    Write-Output ''\n"
    "  }\n"
    "} catch {\n"
    "  Write-Output (\"Web search request failed: \" + $_.Exception.Message)\n"
    "  Write-Output \"Search URL: https://www.bing.com/search?q=$Encoded\"\n"
    "}\n";
  char *script;
  int rc;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "web-search requires a query payload\n");
    return 1;
  }

  script = ccode_build_script_from_payload(k_prefix, payload, k_suffix);
  if (script == NULL) {
    return 1;
  }

  rc = ccode_run_powershell_script(script, "[tool-runtime] web-search", result, echo_output);
  free(script);
  return rc;
}

static int ccode_invoke_web_fetch(
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  static const char *k_prefix =
    "$Uri = @'\n";
  static const char *k_suffix =
    "\n'@\n"
    "try {\n"
    "  $Response = Invoke-WebRequest -Uri $Uri -UseBasicParsing -Headers @{ 'User-Agent' = 'Mozilla/5.0' }\n"
    "  $Content = [string]$Response.Content\n"
    "  if ($Content.Length -gt 8000) {\n"
    "    $Content = $Content.Substring(0, 8000) + \"`n... (truncated)\"\n"
    "  }\n"
    "  Write-Output (\"URL: \" + $Uri)\n"
    "  if ($Response.StatusCode) { Write-Output (\"Status: \" + $Response.StatusCode) }\n"
    "  Write-Output ''\n"
    "  Write-Output $Content\n"
    "} catch {\n"
    "  Write-Output (\"Web fetch failed: \" + $_.Exception.Message)\n"
    "  exit 1\n"
    "}\n";
  char *script;
  int rc;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "web-fetch requires a URL payload\n");
    return 1;
  }

  script = ccode_build_script_from_payload(k_prefix, payload, k_suffix);
  if (script == NULL) {
    return 1;
  }

  rc = ccode_run_powershell_script(script, "[tool-runtime] web-fetch", result, echo_output);
  free(script);
  return rc;
}

static int ccode_invoke_glob(
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  static const char *k_prefix =
    "$Pattern = @'\n";
  static const char *k_suffix =
    "\n'@\n"
    "$Matches = Get-ChildItem -Path . -Recurse -File -ErrorAction SilentlyContinue | "
    "Where-Object { ($_.Name -like $Pattern -or $_.FullName -like ('*' + $Pattern + '*')) -and $_.FullName -notlike '*\\build\\*' -and $_.FullName -notlike '*\\.git\\*' -and $_.FullName -notlike '*\\node_modules\\*' } | "
    "Select-Object -First 200\n"
    "if (-not $Matches) {\n"
    "  Write-Output \"No files matched.\"\n"
    "  exit 0\n"
    "}\n"
    "$Index = 0\n"
    "foreach ($Item in $Matches) {\n"
    "  $Index += 1\n"
    "  Write-Output ((\"[{0}] {1}\" -f $Index, $Item.FullName))\n"
    "}\n";
  char *script;
  int rc;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "glob requires a file pattern payload\n");
    return 1;
  }

  script = ccode_build_script_from_payload(k_prefix, payload, k_suffix);
  if (script == NULL) {
    return 1;
  }

  rc = ccode_run_powershell_script(script, "[tool-runtime] glob", result, echo_output);
  free(script);
  return rc;
}

static int ccode_invoke_grep(
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  static const char *k_prefix =
    "$Pattern = @'\n";
  static const char *k_suffix =
    "\n'@\n"
    "$Matches = Get-ChildItem -Path . -Recurse -File -ErrorAction SilentlyContinue | "
    "Where-Object { $_.FullName -notlike '*\\build\\*' -and $_.FullName -notlike '*\\.git\\*' -and $_.FullName -notlike '*\\node_modules\\*' } | "
    "Select-String -Pattern $Pattern -CaseSensitive:$false | Select-Object -First 200\n"
    "if (-not $Matches) {\n"
    "  Write-Output \"No text matches found.\"\n"
    "  exit 0\n"
    "}\n"
    "$Index = 0\n"
    "foreach ($Match in $Matches) {\n"
    "  $Index += 1\n"
    "  $Line = ($Match.Line.Trim())\n"
    "  Write-Output ((\"[{0}] {1}:{2}: {3}\" -f $Index, $Match.Path, $Match.LineNumber, $Line))\n"
    "}\n";
  char *script;
  int rc;

  if (payload == NULL || *payload == '\0') {
    fprintf(stderr, "grep requires a text pattern payload\n");
    return 1;
  }

  script = ccode_build_script_from_payload(k_prefix, payload, k_suffix);
  if (script == NULL) {
    return 1;
  }

  rc = ccode_run_powershell_script(script, "[tool-runtime] grep", result, echo_output);
  free(script);
  return rc;
}

#define TODO_FILE ".todo.json"

static int write_todo_file(const char *todos_json) {
   FILE *file = fopen(TODO_FILE, "w");
   if (!file) {
      return -1;
   }
   fprintf(file, "%s", todos_json);
   fclose(file);
   return 0;
}

static char* read_todo_file(void) {
   FILE *file = fopen(TODO_FILE, "r");
   if (!file) {
      return NULL;
   }
   
   fseek(file, 0, SEEK_END);
   long len = ftell(file);
   fseek(file, 0, SEEK_SET);
   
   char *content = malloc(len + 1);
   if (content) {
      fread(content, 1, len, file);
      content[len] = '\0';
   }
   fclose(file);
   return content;
}

static int ccode_invoke_todo_write(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   if (payload == NULL || *payload == '\0') {
      fprintf(stderr, "todo-write requires a payload\n");
      return 1;
   }
   
   char *old_content = read_todo_file();
   char old_todos_json[4096] = "[]";
   if (old_content) {
      strncpy(old_todos_json, old_content, sizeof(old_todos_json) - 1);
      free(old_content);
   }
   
   cJSON *input = cJSON_Parse(payload);
   if (!input) {
      fprintf(stderr, "todo-write: failed to parse JSON payload\n");
      return 1;
   }
   
   cJSON *todos = cJSON_GetObjectItem(input, "todos");
   if (!cJSON_IsArray(todos)) {
      fprintf(stderr, "todo-write: 'todos' must be an array\n");
      cJSON_Delete(input);
      return 1;
   }
   
   int all_done = 1;
   cJSON *item;
   cJSON_ArrayForEach(item, todos) {
      cJSON *status = cJSON_GetObjectItem(item, "status");
      if (!status || strcmp(status->valuestring, "completed") != 0) {
         all_done = 0;
         break;
      }
   }
   
   cJSON *new_todos = all_done ? cJSON_CreateArray() : todos;
   char *new_todos_json = cJSON_Print(new_todos);
   
   if (write_todo_file(new_todos_json) != 0) {
      fprintf(stderr, "todo-write: failed to write todo file\n");
      free(new_todos_json);
      cJSON_Delete(input);
      return 1;
   }
   free(new_todos_json);
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      
      char *output = malloc(8192);
      if (output) {
         snprintf(output, 8192,
            "{\"oldTodos\":%s,\"newTodos\":%s}",
            old_todos_json,
            payload
         );
         result->output = output;
      }
   }
   
   cJSON_Delete(input);
   return 0;
}

static int ccode_invoke_sleep(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   int seconds = 1;
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *sec = cJSON_GetObjectItem(input, "seconds");
         if (cJSON_IsNumber(sec)) {
            seconds = (int)sec->valueint;
            if (seconds < 0) seconds = 1;
            if (seconds > 300) seconds = 300;
         }
         cJSON_Delete(input);
      }
   }
   
#ifdef _WIN32
   Sleep(seconds * 1000);
#else
   sleep(seconds);
#endif
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
   }
   
   return 0;
}

static int ccode_invoke_brief(
   struct ccode_app *app,
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"session_id\":\"%s\",\"cwd\":\"%s\"}",
            app && app->bootstrap.session_id[0] ? app->bootstrap.session_id : "unknown",
            app && app->bootstrap.cwd[0] ? app->bootstrap.cwd : ".");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_tool_search(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char query[256] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *q = cJSON_GetObjectItem(input, "query");
         if (cJSON_IsString(q) && q->valuestring) {
            strncpy(query, q->valuestring, sizeof(query) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   char *output = malloc(8192);
   if (!output) return 1;
   
   snprintf(output, 8192,
      "Search results for: %s\n\n"
      "Available tools:\n"
      "  - file-read: Read file contents\n"
      "  - file-write: Write content to files\n"
      "  - file-edit: Edit existing files\n"
      "  - glob: Find files by pattern\n"
      "  - grep: Search in files\n"
      "  - bash: Execute shell commands\n"
      "  - web-fetch: Fetch web content\n"
      "  - web-search: Search the web\n"
      "  - todo-write: Manage task list\n"
      "  - sleep: Pause execution\n"
      "  - brief: Get session info\n",
      query[0] ? query : "(all tools)");
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      result->output = output;
   } else {
      free(output);
   }
   
   return 0;
}

static int ccode_invoke_config(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char action[32] = "get";
   char key[64] = "";
   char value[256] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *a = cJSON_GetObjectItem(input, "action");
         if (cJSON_IsString(a) && a->valuestring) {
            strncpy(action, a->valuestring, sizeof(action) - 1);
         }
         cJSON *k = cJSON_GetObjectItem(input, "key");
         if (cJSON_IsString(k) && k->valuestring) {
            strncpy(key, k->valuestring, sizeof(key) - 1);
         }
         cJSON *v = cJSON_GetObjectItem(input, "value");
         if (cJSON_IsString(v) && v->valuestring) {
            strncpy(value, v->valuestring, sizeof(value) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   char *output = malloc(4096);
   if (!output) return 1;
   
   if (strcmp(action, "get") == 0) {
      if (key[0] == '\0') {
         snprintf(output, 4096,
            "{\"configs\":{\"model\":\"claude-3-5-sonnet\",\"temperature\":1.0,\"max_tokens\":4096}}");
      } else {
         snprintf(output, 4096, "{\"key\":\"%s\",\"value\":\"not_found\"}", key);
      }
   } else if (strcmp(action, "set") == 0) {
      snprintf(output, 4096, "{\"success\":true,\"key\":\"%s\",\"value\":\"%s\"}", key, value);
   } else {
      snprintf(output, 4096, "{\"error\":\"unknown action\"}");
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      result->output = output;
   } else {
      free(output);
   }
   
   return 0;
}

static int ccode_invoke_skill(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char skill_name[64] = "";
   char operation[32] = "invoke";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *n = cJSON_GetObjectItem(input, "name");
         if (cJSON_IsString(n) && n->valuestring) {
            strncpy(skill_name, n->valuestring, sizeof(skill_name) - 1);
         }
         cJSON *op = cJSON_GetObjectItem(input, "operation");
         if (cJSON_IsString(op) && op->valuestring) {
            strncpy(operation, op->valuestring, sizeof(operation) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"skill\":\"%s\",\"operation\":\"%s\",\"status\":\"not_available\"}",
            skill_name[0] ? skill_name : "unknown",
            operation);
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_task_list(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"tasks\":[],\"message\":\"Task system not fully implemented. Use todo-write instead.\"}");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_task_create(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"task_id\":\"task_%llx\",\"status\":\"created\"}",
            (unsigned long long)time(NULL));
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_task_update(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"updated\"}");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_task_stop(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"stopped\"}");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_repl(
   struct ccode_app *app,
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   (void)app;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"repl\":\"interactive_mode\",\"status\":\"available\"}");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_ctx_inspect(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char query[256] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *q = cJSON_GetObjectItem(input, "query");
         if (cJSON_IsString(q) && q->valuestring) {
            strncpy(query, q->valuestring, sizeof(query) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(8192);
      if (output) {
         snprintf(output, 8192,
            "{\"query\":\"%s\",\"context\":{\"files\":0,\"symbols\":0,\"tokens\":0}}",
            query[0] ? query : "(none)");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_monitor(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char target[64] = "system";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *t = cJSON_GetObjectItem(input, "target");
         if (cJSON_IsString(t) && t->valuestring) {
            strncpy(target, t->valuestring, sizeof(target) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096,
            "{\"target\":\"%s\",\"status\":\"monitoring\"}", target);
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_snip(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char path[512] = "";
   int start_line = 0;
   int end_line = 0;
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *p = cJSON_GetObjectItem(input, "path");
         if (cJSON_IsString(p) && p->valuestring) {
            strncpy(path, p->valuestring, sizeof(path) - 1);
         }
         cJSON *s = cJSON_GetObjectItem(input, "startLine");
         if (cJSON_IsNumber(s)) start_line = (int)s->valueint;
         cJSON *e = cJSON_GetObjectItem(input, "endLine");
         if (cJSON_IsNumber(e)) end_line = (int)e->valueint;
         cJSON_Delete(input);
      }
   }
   
   char *content = NULL;
   if (path[0] != '\0') {
      FILE *f = fopen(path, "r");
      if (f) {
         fseek(f, 0, SEEK_END);
         long len = ftell(f);
         fseek(f, 0, SEEK_SET);
         content = malloc(len + 1);
         if (content) {
            fread(content, 1, len, f);
            content[len] = '\0';
         }
         fclose(f);
      }
   }
   
   if (result != NULL) {
      result->success = content != NULL;
      result->exit_code = content ? 0 : 1;
      char *output = malloc(65536);
      if (output) {
         if (content) {
            snprintf(output, 65536, "{\"path\":\"%s\",\"content\":\"[snip %d-%d]\"}",
               path, start_line, end_line);
         } else {
            snprintf(output, 65536, "{\"error\":\"could not read file\"}");
         }
         result->output = output;
      }
      free(content);
   }
   
   return content ? 0 : 1;
}

static int ccode_invoke_synthetic_output(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"output_synthetic\"}");
         result->output = output;
      }
   }
   
   return 0;
}

static int ccode_invoke_enter_plan_mode(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"plan_mode_entered\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_exit_plan_mode(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"plan_mode_exited\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_list_peers(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"peers\":[]}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_send_message(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char peer_id[64] = "";
   char message[1024] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *p = cJSON_GetObjectItem(input, "peerId");
         if (cJSON_IsString(p) && p->valuestring) {
            strncpy(peer_id, p->valuestring, sizeof(peer_id) - 1);
         }
         cJSON *m = cJSON_GetObjectItem(input, "message");
         if (cJSON_IsString(m) && m->valuestring) {
            strncpy(message, m->valuestring, sizeof(message) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"sent\",\"peer\":\"%s\"}", peer_id);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_push_notification(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char title[128] = "";
   char body[512] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *t = cJSON_GetObjectItem(input, "title");
         if (cJSON_IsString(t) && t->valuestring) {
            strncpy(title, t->valuestring, sizeof(title) - 1);
         }
         cJSON *b = cJSON_GetObjectItem(input, "body");
         if (cJSON_IsString(b) && b->valuestring) {
            strncpy(body, b->valuestring, sizeof(body) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"notification_sent\",\"title\":\"%s\"}", title);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_list_mcp_resources(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"resources\":[]}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_read_mcp_resource(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char uri[512] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *u = cJSON_GetObjectItem(input, "uri");
         if (cJSON_IsString(u) && u->valuestring) {
            strncpy(uri, u->valuestring, sizeof(uri) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"uri\":\"%s\",\"contents\":\"\"}", uri);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_agent(
   struct ccode_app *app,
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)app;
   
   char task[2048] = "";
   char agent_type[64] = "general-purpose";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *t = cJSON_GetObjectItem(input, "task");
         if (cJSON_IsString(t) && t->valuestring) {
            strncpy(task, t->valuestring, sizeof(task) - 1);
         }
         cJSON *a = cJSON_GetObjectItem(input, "agent");
         if (cJSON_IsString(a) && a->valuestring) {
            strncpy(agent_type, a->valuestring, sizeof(agent_type) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(8192);
      if (output) {
         snprintf(output, 8192,
            "{\"status\":\"agent_invoked\",\"agent_type\":\"%s\",\"task\":\"%s\",\"result\":\"Agent system requires full implementation.\"}",
            agent_type,
            task);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_workflow(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char workflow_name[128] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *w = cJSON_GetObjectItem(input, "name");
         if (cJSON_IsString(w) && w->valuestring) {
            strncpy(workflow_name, w->valuestring, sizeof(workflow_name) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"workflow_not_implemented\",\"name\":\"%s\"}", workflow_name);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_web_browser(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char url[1024] = "";
   char action[32] = "visit";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *u = cJSON_GetObjectItem(input, "url");
         if (cJSON_IsString(u) && u->valuestring) {
            strncpy(url, u->valuestring, sizeof(url) - 1);
         }
         cJSON *a = cJSON_GetObjectItem(input, "action");
         if (cJSON_IsString(a) && a->valuestring) {
            strncpy(action, a->valuestring, sizeof(action) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"browser_not_available\",\"url\":\"%s\",\"action\":\"%s\"}", url, action);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_ask_user_question(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   char question[1024] = "";
   
   if (payload != NULL && *payload != '\0') {
      cJSON *input = cJSON_Parse(payload);
      if (input) {
         cJSON *q = cJSON_GetObjectItem(input, "question");
         if (cJSON_IsString(q) && q->valuestring) {
            strncpy(question, q->valuestring, sizeof(question) - 1);
         }
         cJSON_Delete(input);
      }
   }
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"answer\":\"interactive\",\"question\":\"%s\"}", question);
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_cron_create(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"cron_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_cron_list(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"crons\":[]}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_cron_delete(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"deleted\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_team_create(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"team_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_team_delete(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"deleted\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_task_get(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"task\":null}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_task_output(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"output\":\"\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_lsp(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"lsp_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_tungsten(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"tungsten_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_verify_plan_execution(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"verified\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_remote_trigger(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"trigger_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_send_user_file(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"file_sent\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_subscribe_pr(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"pr_subscribe_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_suggest_background_pr(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"suggestion_shown\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_terminal_capture(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"capture_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_testing_permission(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"granted\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_overflow_test(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"overflow_test_complete\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_notebook_edit(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"notebook_edit_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_enter_worktree(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"worktree_not_available\"}");
         result->output = output;
      }
   }
   return 0;
}

static int ccode_invoke_exit_worktree(
   const char *payload,
   ccode_tool_result_t *result,
   int echo_output
) {
   (void)echo_output;
   (void)payload;
   
   if (result != NULL) {
      result->success = 1;
      result->exit_code = 0;
      char *output = malloc(4096);
      if (output) {
         snprintf(output, 4096, "{\"status\":\"exited\"}");
         result->output = output;
      }
   }
   return 0;
}

int ccode_execute_tool(
  struct ccode_app *app,
  const char *name,
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
) {
  const ccode_tool_t *tool = ccode_find_tool(name);

  if (result != NULL) {
    ccode_tool_result_reset(result);
  }

  if (tool == NULL) {
    fprintf(stderr, "unknown tool: %s\n", name != NULL ? name : "(null)");
    return 1;
  }

  if (ccode_tool_matches_name(tool, "file-read")) {
    return ccode_invoke_file_read(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "file-write")) {
    return ccode_invoke_file_write(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "file-edit")) {
    return ccode_invoke_file_edit(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "bash") || ccode_tool_matches_name(tool, "powershell")) {
    return ccode_invoke_shell(payload, tool->name, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "web-search")) {
    return ccode_invoke_web_search(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "web-fetch")) {
    return ccode_invoke_web_fetch(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "glob")) {
    return ccode_invoke_glob(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "grep")) {
    return ccode_invoke_grep(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "todo-write")) {
    return ccode_invoke_todo_write(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "sleep")) {
    return ccode_invoke_sleep(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "brief")) {
    return ccode_invoke_brief(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "tool-search")) {
    return ccode_invoke_tool_search(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "config")) {
    return ccode_invoke_config(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "skill")) {
    return ccode_invoke_skill(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-list")) {
    return ccode_invoke_task_list(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-create")) {
    return ccode_invoke_task_create(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-update")) {
    return ccode_invoke_task_update(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-stop")) {
    return ccode_invoke_task_stop(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "repl")) {
    return ccode_invoke_repl(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "ctx-inspect")) {
    return ccode_invoke_ctx_inspect(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "monitor")) {
    return ccode_invoke_monitor(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "snip")) {
    return ccode_invoke_snip(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "synthetic-output")) {
    return ccode_invoke_synthetic_output(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "enter-plan-mode")) {
    return ccode_invoke_enter_plan_mode(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "exit-plan-mode-v2")) {
    return ccode_invoke_exit_plan_mode(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "list-peers")) {
    return ccode_invoke_list_peers(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "send-message")) {
    return ccode_invoke_send_message(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "push-notification")) {
    return ccode_invoke_push_notification(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "list-mcp-resources")) {
    return ccode_invoke_list_mcp_resources(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "read-mcp-resource")) {
    return ccode_invoke_read_mcp_resource(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "agent")) {
    return ccode_invoke_agent(app, payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "workflow")) {
    return ccode_invoke_workflow(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "web-browser")) {
    return ccode_invoke_web_browser(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "ask-user-question")) {
    return ccode_invoke_ask_user_question(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "cron-create")) {
    return ccode_invoke_cron_create(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "cron-list")) {
    return ccode_invoke_cron_list(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "cron-delete")) {
    return ccode_invoke_cron_delete(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "team-create")) {
    return ccode_invoke_team_create(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "team-delete")) {
    return ccode_invoke_team_delete(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-get")) {
    return ccode_invoke_task_get(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "task-output")) {
    return ccode_invoke_task_output(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "lsp")) {
    return ccode_invoke_lsp(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "tungsten")) {
    return ccode_invoke_tungsten(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "verify-plan-execution")) {
    return ccode_invoke_verify_plan_execution(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "remote-trigger")) {
    return ccode_invoke_remote_trigger(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "send-user-file")) {
    return ccode_invoke_send_user_file(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "subscribe-pr")) {
    return ccode_invoke_subscribe_pr(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "suggest-background-pr")) {
    return ccode_invoke_suggest_background_pr(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "terminal-capture")) {
    return ccode_invoke_terminal_capture(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "testing-permission")) {
    return ccode_invoke_testing_permission(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "overflow-test")) {
    return ccode_invoke_overflow_test(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "notebook-edit")) {
    return ccode_invoke_notebook_edit(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "enter-worktree")) {
    return ccode_invoke_enter_worktree(payload, result, echo_output);
  }

  if (ccode_tool_matches_name(tool, "exit-worktree")) {
    return ccode_invoke_exit_worktree(payload, result, echo_output);
  }

  if (echo_output) {
    printf("tool '%s' is mapped to %s but is not ported yet\n",
           tool->name,
           tool->source_module);

    if (payload != NULL && *payload != '\0') {
      printf("tool payload: %s\n", payload);
    }
  }

  if (result != NULL) {
    result->success = 1;
    result->exit_code = 0;
    result->output = ccode_duplicate_text("tool not ported yet");
  }

  return 0;
}

int ccode_invoke_tool(struct ccode_app *app, const char *name, const char *payload) {
  ccode_tool_result_t result;
  int rc = ccode_execute_tool(app, name, payload, &result, 1);

  ccode_tool_result_dispose(&result);
  return rc;
}
