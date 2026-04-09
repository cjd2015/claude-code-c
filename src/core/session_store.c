#include "ccode/app.h"

#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define CCODE_MKDIR(path) _mkdir(path)
#else

#define CCODE_MKDIR(path) mkdir(path, 0755)
#endif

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

static char *ccode_hex_encode_text(const char *text) {
  static const char *k_hex = "0123456789abcdef";
  size_t i;
  size_t length;
  char *encoded;

  if (text == NULL) {
    return ccode_duplicate_text("");
  }

  length = strlen(text);
  encoded = (char *)malloc(length * 2 + 1);
  if (encoded == NULL) {
    return NULL;
  }

  for (i = 0; i < length; ++i) {
    unsigned char value = (unsigned char)text[i];
    encoded[i * 2] = k_hex[value >> 4];
    encoded[i * 2 + 1] = k_hex[value & 0x0f];
  }
  encoded[length * 2] = '\0';
  return encoded;
}

static int ccode_hex_value(char value) {
  if (value >= '0' && value <= '9') {
    return value - '0';
  }
  if (value >= 'a' && value <= 'f') {
    return 10 + (value - 'a');
  }
  if (value >= 'A' && value <= 'F') {
    return 10 + (value - 'A');
  }
  return -1;
}

static char *ccode_hex_decode_text(const char *hex_text) {
  size_t i;
  size_t length;
  char *decoded;

  if (hex_text == NULL) {
    return NULL;
  }

  length = strlen(hex_text);
  if (length % 2 != 0) {
    return NULL;
  }

  decoded = (char *)malloc(length / 2 + 1);
  if (decoded == NULL) {
    return NULL;
  }

  for (i = 0; i < length; i += 2) {
    int high = ccode_hex_value(hex_text[i]);
    int low = ccode_hex_value(hex_text[i + 1]);

    if (high < 0 || low < 0) {
      free(decoded);
      return NULL;
    }

    decoded[i / 2] = (char)((high << 4) | low);
  }
  decoded[length / 2] = '\0';
  return decoded;
}

static const char *ccode_role_name(ccode_message_role_t role) {
  return ccode_message_role_name(role);
}

static ccode_message_role_t ccode_role_from_name(const char *name) {
  if (name == NULL) {
    return CCODE_MESSAGE_ROLE_USER;
  }
  if (strcmp(name, "system") == 0) {
    return CCODE_MESSAGE_ROLE_SYSTEM;
  }
  if (strcmp(name, "assistant") == 0) {
    return CCODE_MESSAGE_ROLE_ASSISTANT;
  }
  return CCODE_MESSAGE_ROLE_USER;
}

int ccode_session_store_ensure_dir(char *path_buffer, size_t path_buffer_size) {
  if (path_buffer == NULL || path_buffer_size == 0) {
    return 1;
  }

  if (snprintf(path_buffer, path_buffer_size, "%s", "sessions") < 0) {
    return 1;
  }

  if (CCODE_MKDIR(path_buffer) != 0) {
    if (errno != EEXIST) {
      return 1;
    }
  }

  return 0;
}

static int ccode_session_store_build_path(
  const char *session_id,
  char *path_buffer,
  size_t path_buffer_size
) {
  char directory[CCODE_SESSION_STORE_PATH_MAX];

  if (session_id == NULL || *session_id == '\0' || path_buffer == NULL || path_buffer_size == 0) {
    return 1;
  }

  if (ccode_session_store_ensure_dir(directory, sizeof(directory)) != 0) {
    return 1;
  }

  if (snprintf(path_buffer, path_buffer_size, "%s\\%s.session", directory, session_id) < 0) {
    return 1;
  }

  return 0;
}

static int ccode_session_store_find_latest(char *session_id, size_t session_id_size) {
  char directory[CCODE_SESSION_STORE_PATH_MAX];
  WIN32_FIND_DATAA find_data;
  HANDLE handle;
  int found = 0;
  FILETIME newest_time = {0};

  if (session_id == NULL || session_id_size == 0) {
    return 1;
  }

  session_id[0] = '\0';
  if (ccode_session_store_ensure_dir(directory, sizeof(directory)) != 0) {
    return 1;
  }

  {
    char pattern[CCODE_SESSION_STORE_PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s\\*.session", directory);
    handle = FindFirstFileA(pattern, &find_data);
  }

  if (handle == INVALID_HANDLE_VALUE) {
    return 1;
  }

  do {
    const char *name = find_data.cFileName;
    const char *suffix = strstr(name, ".session");

    if (suffix != NULL && CompareFileTime(&find_data.ftLastWriteTime, &newest_time) >= 0) {
      size_t length = (size_t)(suffix - name);
      if (length >= session_id_size) {
        length = session_id_size - 1;
      }
      memcpy(session_id, name, length);
      session_id[length] = '\0';
      newest_time = find_data.ftLastWriteTime;
      found = 1;
    }
  } while (FindNextFileA(handle, &find_data));

  FindClose(handle);
  return found ? 0 : 1;
}

int ccode_session_store_save(const struct ccode_app *app) {
  char path[CCODE_SESSION_STORE_PATH_MAX];
  FILE *file;
  const ccode_message_t *messages;
  size_t count;
  size_t i;

  if (app == NULL) {
    return 1;
  }

  if (ccode_session_store_build_path(app->bootstrap.session_id, path, sizeof(path)) != 0) {
    return 1;
  }

  file = fopen(path, "wb");
  if (file == NULL) {
    return 1;
  }

  fprintf(file, "@session_id\t%s\n", app->bootstrap.session_id);
  fprintf(file, "@provider\t%s\n", app->provider.active_provider);
  fprintf(file, "@model\t%s\n", app->provider.active_model);
  fprintf(file, "@turns\t%zu\n", app->engine.submitted_turns);

  messages = ccode_query_engine_messages(&app->engine);
  count = ccode_query_engine_message_count(&app->engine);
  for (i = 0; i < count; ++i) {
    char *encoded = ccode_hex_encode_text(messages[i].content);

    if (encoded == NULL) {
      fclose(file);
      return 1;
    }

    fprintf(file, "%s\t%s\n", ccode_role_name(messages[i].role), encoded);
    free(encoded);
  }

  fclose(file);
  return 0;
}

int ccode_session_store_load(struct ccode_app *app, const char *session_id_or_empty) {
  char session_id[CCODE_SESSION_ID_LENGTH];
  char path[CCODE_SESSION_STORE_PATH_MAX];
  char line[8192];
  FILE *file;
  size_t prompt_count = 0;
  size_t turn_count = 0;

  if (app == NULL) {
    return 1;
  }

  if (session_id_or_empty != NULL && *session_id_or_empty != '\0') {
    snprintf(session_id, sizeof(session_id), "%s", session_id_or_empty);
  } else if (ccode_session_store_find_latest(session_id, sizeof(session_id)) != 0) {
    return 1;
  }

  if (ccode_session_store_build_path(session_id, path, sizeof(path)) != 0) {
    return 1;
  }

  file = fopen(path, "rb");
  if (file == NULL) {
    return 1;
  }

  ccode_app_reset_session(app);
  snprintf(app->bootstrap.session_id, sizeof(app->bootstrap.session_id), "%s", session_id);

  while (fgets(line, sizeof(line), file) != NULL) {
    char *tab = strchr(line, '\t');
    char *name;
    char *payload;

    if (tab == NULL) {
      continue;
    }

    *tab = '\0';
    name = line;
    payload = tab + 1;
    {
      char *end = payload + strlen(payload);
      while (end > payload && (end[-1] == '\r' || end[-1] == '\n')) {
        end[-1] = '\0';
        end--;
      }
    }

    if (strcmp(name, "@provider") == 0) {
      snprintf(app->provider.active_provider, sizeof(app->provider.active_provider), "%s", payload);
      app->provider.enabled = 1;
      continue;
    }
    if (strcmp(name, "@model") == 0) {
      snprintf(app->provider.active_model, sizeof(app->provider.active_model), "%s", payload);
      continue;
    }
    if (strcmp(name, "@turns") == 0) {
      turn_count = (size_t)strtoul(payload, NULL, 10);
      continue;
    }
    if (name[0] == '@') {
      continue;
    }

    {
      char *decoded = ccode_hex_decode_text(payload);
      if (decoded != NULL) {
        ccode_query_engine_add_message(&app->engine, ccode_role_from_name(name), decoded);
        if (strcmp(name, "user") == 0) {
          prompt_count += 1;
        }
        free(decoded);
      }
    }
  }

  fclose(file);
  app->engine.submitted_turns = turn_count;
  app->app_state.prompt_count = prompt_count;
  app->app_state.transcript_messages = ccode_query_engine_message_count(&app->engine);
  return 0;
}

void ccode_session_store_list(void) {
  char directory[CCODE_SESSION_STORE_PATH_MAX];
  WIN32_FIND_DATAA find_data;
  HANDLE handle;

  if (ccode_session_store_ensure_dir(directory, sizeof(directory)) != 0) {
    return;
  }

  {
    char pattern[CCODE_SESSION_STORE_PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s\\*.session", directory);
    handle = FindFirstFileA(pattern, &find_data);
  }

  if (handle == INVALID_HANDLE_VALUE) {
    printf("no saved sessions\n");
    return;
  }

  printf("saved sessions\n");
  do {
    printf("  %s\n", find_data.cFileName);
  } while (FindNextFileA(handle, &find_data));

  FindClose(handle);
}
