#include "ccode/provider.h"

#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define CCODE_POPEN _popen
#define CCODE_PCLOSE _pclose
#else

#define CCODE_POPEN popen
#define CCODE_PCLOSE pclose
#endif

static FILE *ccode_open_readonly_file(const char *path);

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

static int ccode_path_exists(const char *path) {
  FILE *file;

  if (path == NULL || *path == '\0') {
    return 0;
  }

  file = ccode_open_readonly_file(path);
  if (file == NULL) {
    return 0;
  }

  fclose(file);
  return 1;
}

static FILE *ccode_open_readonly_file(const char *path) {
  FILE *file = NULL;

#ifdef _WIN32
  if (fopen_s(&file, path, "rb") != 0) {
    return NULL;
  }
  return file;
#else
  return fopen(path, "rb");
#endif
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

static int ccode_write_messages_file(
  const ccode_provider_message_t *messages,
  size_t message_count,
  char *path_buffer,
  size_t path_buffer_size
) {
  FILE *file;
  size_t i;

#ifdef _WIN32
  {
    char temp_dir[MAX_PATH];
    char temp_file[MAX_PATH];
    DWORD dir_length = GetTempPathA((DWORD)sizeof(temp_dir), temp_dir);

    if (dir_length == 0 || dir_length > sizeof(temp_dir)) {
      return 1;
    }

    if (GetTempFileNameA(temp_dir, "ccm", 0, temp_file) == 0) {
      return 1;
    }

    if (snprintf(path_buffer, path_buffer_size, "%s.msgs", temp_file) < 0) {
      DeleteFileA(temp_file);
      return 1;
    }
    DeleteFileA(temp_file);
  }
#else
  if (snprintf(path_buffer, path_buffer_size, "/tmp/claude-code-c-messages.txt") < 0) {
    return 1;
  }
#endif

  file = fopen(path_buffer, "wb");
  if (file == NULL) {
    return 1;
  }

  for (i = 0; i < message_count; ++i) {
    char *encoded = ccode_hex_encode_text(messages[i].content);

    if (encoded == NULL) {
      fclose(file);
      remove(path_buffer);
      return 1;
    }

    fprintf(file, "%s\t%s\n", messages[i].role != NULL ? messages[i].role : "user", encoded);
    free(encoded);
  }

  fclose(file);
  return 0;
}

int ccode_provider_state_init(ccode_provider_state_t *state) {
  const char *env_config = getenv("CCODE_PROVIDER_CONFIG");
  const char *env_provider = getenv("CCODE_PROVIDER");
  const char *env_model = getenv("CCODE_MODEL");
  int has_any_key =
    (getenv("ANTHROPIC_API_KEY") != NULL) ||
    (getenv("OPENAI_API_KEY") != NULL) ||
    (getenv("CCODE_API_KEY") != NULL) ||
    (getenv("DEEPSEEK_API_KEY") != NULL) ||
    (getenv("DASHSCOPE_API_KEY") != NULL) ||
    (getenv("MOONSHOT_API_KEY") != NULL);

  if (state == NULL) {
    return 1;
  }

  memset(state, 0, sizeof(*state));

  if (env_config != NULL && *env_config != '\0') {
    snprintf(state->config_path, sizeof(state->config_path), "%s", env_config);
  } else if (ccode_path_exists("providers.json")) {
    snprintf(state->config_path, sizeof(state->config_path), "%s", "providers.json");
  } else if (has_any_key && ccode_path_exists("providers.example.json")) {
    snprintf(state->config_path, sizeof(state->config_path), "%s", "providers.example.json");
  }

  if (env_provider != NULL && *env_provider != '\0') {
    snprintf(state->active_provider, sizeof(state->active_provider), "%s", env_provider);
  } else {
    snprintf(state->active_provider, sizeof(state->active_provider), "%s", "default");
  }

  if (env_model != NULL && *env_model != '\0') {
    snprintf(state->active_model, sizeof(state->active_model), "%s", env_model);
  }

  state->enabled =
    state->config_path[0] != '\0' ||
    has_any_key;

  return 0;
}

void ccode_provider_print_status(const ccode_provider_state_t *state) {
  if (state == NULL) {
    return;
  }

  printf("provider state\n");
  printf("  enabled        : %s\n", state->enabled ? "true" : "false");
  printf("  config_path    : %s\n", state->config_path[0] != '\0' ? state->config_path : "(none)");
  printf("  active_provider: %s\n", state->active_provider[0] != '\0' ? state->active_provider : "(unset)");
  printf("  active_model   : %s\n", state->active_model[0] != '\0' ? state->active_model : "(provider default)");
}

int ccode_provider_set_active_provider(ccode_provider_state_t *state, const char *provider_name) {
  if (state == NULL || provider_name == NULL || *provider_name == '\0') {
    return 1;
  }

  if (state->config_path[0] == '\0' && ccode_path_exists("providers.example.json")) {
    snprintf(state->config_path, sizeof(state->config_path), "%s", "providers.example.json");
  }

  snprintf(state->active_provider, sizeof(state->active_provider), "%s", provider_name);
  state->enabled = 1;
  return 0;
}

int ccode_provider_set_model(ccode_provider_state_t *state, const char *model_name) {
  if (state == NULL || model_name == NULL || *model_name == '\0') {
    return 1;
  }

  snprintf(state->active_model, sizeof(state->active_model), "%s", model_name);
  state->enabled = 1;
  return 0;
}

void ccode_provider_response_dispose(ccode_provider_response_t *response) {
  if (response == NULL) {
    return;
  }

  free(response->text);
  response->text = NULL;
  response->success = 0;
  response->error[0] = '\0';
}

static int ccode_provider_response_append(
  ccode_provider_response_t *response,
  const char *text
) {
  char *next;
  size_t current_length;
  size_t text_length;

  if (response == NULL || text == NULL) {
    return 0;
  }

  current_length = response->text != NULL ? strlen(response->text) : 0;
  text_length = strlen(text);

  next = (char *)realloc(response->text, current_length + text_length + 1);
  if (next == NULL) {
    return 1;
  }

  response->text = next;
  memcpy(response->text + current_length, text, text_length + 1);
  return 0;
}

int ccode_provider_stream_chat(
  const ccode_provider_state_t *state,
  const ccode_provider_message_t *messages,
  size_t message_count,
  ccode_provider_response_t *response,
  int echo_output
) {
  char messages_path[CCODE_PROVIDER_PATH_MAX];
  char command[CCODE_PROVIDER_PATH_MAX * 4];
  FILE *pipe;
  char line[8192];

  if (state == NULL || response == NULL || !state->enabled) {
    return 1;
  }

  memset(response, 0, sizeof(*response));
  if (ccode_write_messages_file(messages, message_count, messages_path, sizeof(messages_path)) != 0) {
    snprintf(response->error, sizeof(response->error), "%s", "failed to write provider messages file");
    return 1;
  }

  snprintf(
    command,
    sizeof(command),
    "python tools\\provider_bridge.py --messages-file \"%s\" --provider \"%s\"%s%s%s%s",
    messages_path,
    state->active_provider[0] != '\0' ? state->active_provider : "default",
    state->config_path[0] != '\0' ? " --config \"" : "",
    state->config_path[0] != '\0' ? state->config_path : "",
    state->config_path[0] != '\0' ? "\"" : "",
    state->active_model[0] != '\0' ? "" : ""
  );

  if (state->active_model[0] != '\0') {
    strncat(command, " --model \"", sizeof(command) - strlen(command) - 1);
    strncat(command, state->active_model, sizeof(command) - strlen(command) - 1);
    strncat(command, "\"", sizeof(command) - strlen(command) - 1);
  }

  pipe = CCODE_POPEN(command, "r");
  if (pipe == NULL) {
    remove(messages_path);
    snprintf(response->error, sizeof(response->error), "%s", "failed to start provider bridge");
    return 1;
  }

  while (fgets(line, sizeof(line), pipe) != NULL) {
    char *tab = strchr(line, '\t');
    char *payload;
    char *decoded;

    if (tab == NULL) {
      continue;
    }

    *tab = '\0';
    payload = tab + 1;
    while (*payload != '\0' && (*payload == '\r' || *payload == '\n')) {
      payload++;
    }
    {
      char *end = payload + strlen(payload);
      while (end > payload && (end[-1] == '\r' || end[-1] == '\n')) {
        end[-1] = '\0';
        end--;
      }
    }

    decoded = ccode_hex_decode_text(payload);
    if (decoded == NULL) {
      continue;
    }

    if (strcmp(line, "TEXT") == 0) {
      if (echo_output) {
        fputs(decoded, stdout);
        fflush(stdout);
      }
      ccode_provider_response_append(response, decoded);
    } else if (strcmp(line, "DONE") == 0) {
      response->success = 1;
      if (response->text == NULL) {
        response->text = ccode_duplicate_text(decoded);
      }
    } else if (strcmp(line, "ERROR") == 0) {
      snprintf(response->error, sizeof(response->error), "%s", decoded);
      free(decoded);
      CCODE_PCLOSE(pipe);
      remove(messages_path);
      return 1;
    }

    free(decoded);
  }

  CCODE_PCLOSE(pipe);
  remove(messages_path);

  if (response->text != NULL) {
    response->success = 1;
    return 0;
  }

  snprintf(response->error, sizeof(response->error), "%s", "provider returned no text");
  return 1;
}
