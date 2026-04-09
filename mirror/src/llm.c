#include "ccode/llm.h"
#include "ccode/app.h"
#include "ccode/stream.h"
#include "ccode/utils/stddefs.h"

typedef void (*ccode_llm_stream_cb)(const char*, size_t, void*);

#ifdef _WIN32

#pragma comment(lib, "winhttp.lib")
#endif

#define MAX_MESSAGES 100

struct ccode_llm_message {
  char role[16];
  char content[4096];
};

struct ccode_llm {
  ccode_llm_config_t config;
  ccode_llm_error_t last_error;
  
  struct ccode_llm_message messages[MAX_MESSAGES];
  int message_count;
  
  bool initialized;
};

static const char *MODEL_NAMES[] = {
  "claude-sonnet-3-5-20241022",
  "claude-3-opus-20240229",
  "claude-3-haiku-20240307",
  "claude-3-5-haiku-20241022"
};

const char *ccode_llm_get_model_name(ccode_llm_model_t model) {
  if (model >= 0 && model < 4) {
    return MODEL_NAMES[model];
  }
  return MODEL_NAMES[0];
}

int ccode_llm_has_api_key(ccode_llm_t *llm) {
  if (llm == NULL) return 0;
  return llm->config.api_key[0] != '\0';
}

ccode_llm_t *ccode_llm_create(void) {
  ccode_llm_t *llm = (ccode_llm_t *)malloc(sizeof(ccode_llm_t));
  if (llm == NULL) return NULL;
  
  memset(llm, 0, sizeof(ccode_llm_t));
  llm->config.model = CCODE_LLM_MODEL_CLAUDE_3_5_SONNET;
  llm->config.max_tokens = 4096;
  llm->config.temperature = 1.0;
  llm->config.stream = false;
  strcpy(llm->config.api_url, "https://api.anthropic.com");
  llm->last_error = CCODE_LLM_ERROR_NONE;
  
  return llm;
}

void ccode_llm_destroy(ccode_llm_t *llm) {
  if (llm != NULL) {
    free(llm);
  }
}

int ccode_llm_init(ccode_llm_t *llm, const ccode_llm_config_t *config) {
  if (llm == NULL || config == NULL) return -1;
  
  llm->config = *config;
  llm->initialized = true;
  llm->message_count = 0;
  
  return 0;
}

int ccode_llm_set_api_key(ccode_llm_t *llm, const char *api_key) {
  if (llm == NULL || api_key == NULL) return -1;
  
  strncpy(llm->config.api_key, api_key, sizeof(llm->config.api_key) - 1);
  llm->config.api_key[sizeof(llm->config.api_key) - 1] = '\0';
  llm->initialized = true;
  
  return 0;
}

int ccode_llm_set_model(ccode_llm_t *llm, ccode_llm_model_t model) {
  if (llm == NULL) return -1;
  
  llm->config.model = model;
  if (model >= 0 && model < 4) {
    strncpy(llm->config.model_name, MODEL_NAMES[model], sizeof(llm->config.model_name) - 1);
  }
  return 0;
}

int ccode_llm_set_model_name(ccode_llm_t *llm, const char *model_name) {
  if (llm == NULL || model_name == NULL) return -1;
  
  strncpy(llm->config.model_name, model_name, sizeof(llm->config.model_name) - 1);
  llm->config.model_name[sizeof(llm->config.model_name) - 1] = '\0';
  return 0;
}

int ccode_llm_set_api_url(ccode_llm_t *llm, const char *api_url) {
  if (llm == NULL || api_url == NULL) return -1;
  
  strncpy(llm->config.api_url, api_url, sizeof(llm->config.api_url) - 1);
  llm->config.api_url[sizeof(llm->config.api_url) - 1] = '\0';
  return 0;
}

int ccode_llm_set_provider(ccode_llm_t *llm, ccode_llm_provider_t provider) {
  if (llm == NULL) return -1;
  
  llm->config.provider = provider;
  
  switch (provider) {
    case CCODE_LLM_PROVIDER_ANTHROPIC:
      strcpy(llm->config.api_url, "https://api.anthropic.com");
      break;
    case CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE:
      if (strcmp(llm->config.api_url, "https://api.anthropic.com") == 0) {
        strcpy(llm->config.api_url, "https://api.openai.com/v1");
      }
      break;
  }
  return 0;
}

ccode_llm_error_t ccode_llm_get_last_error(ccode_llm_t *llm) {
  if (llm == NULL) return CCODE_LLM_ERROR_UNKNOWN;
  return llm->last_error;
}

const char *ccode_llm_error_string(ccode_llm_error_t error) {
  switch (error) {
    case CCODE_LLM_ERROR_NONE: return "No error";
    case CCODE_LLM_ERROR_NETWORK: return "Network error";
    case CCODE_LLM_ERROR_AUTH: return "Authentication error";
    case CCODE_LLM_ERROR_RATE_LIMIT: return "Rate limit exceeded";
    case CCODE_LLM_ERROR_INVALID_REQUEST: return "Invalid request";
    case CCODE_LLM_ERROR_SERVER: return "Server error";
    case CCODE_LLM_ERROR_TIMEOUT: return "Request timeout";
    default: return "Unknown error";
  }
}

void ccode_llm_add_message(ccode_llm_t *llm, const char *role, const char *content) {
  if (llm == NULL || role == NULL || content == NULL) return;
  if (llm->message_count >= MAX_MESSAGES) {
    memmove(llm->messages, llm->messages + 1, 
            (MAX_MESSAGES - 1) * sizeof(struct ccode_llm_message));
    llm->message_count = MAX_MESSAGES - 1;
  }
  
  strncpy(llm->messages[llm->message_count].role, role, 15);
  strncpy(llm->messages[llm->message_count].content, content, 4095);
  llm->message_count++;
}

void ccode_llm_clear_history(ccode_llm_t *llm) {
  if (llm == NULL) return;
  llm->message_count = 0;
}

#ifdef _WIN32
static int http_post_json(const char *host, const char *path, 
                          const char *api_key,
                          const char *json_body,
                          char *response, size_t response_size,
                          int *status_code) {
  wchar_t wHost[256];
  MultiByteToWideChar(CP_UTF8, 0, host, -1, wHost, 256);
  
  HINTERNET session = WinHttpOpen(L"ClaudeCodeC/1.0",
                                   WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                   WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) return -1;
  
  HINTERNET connect = WinHttpConnect(session, wHost, 443, 0);
  if (!connect) {
    WinHttpCloseHandle(session);
    return -1;
  }
  
  wchar_t wPath[512];
  MultiByteToWideChar(CP_UTF8, 0, path, -1, wPath, 512);
  
  HINTERNET request = WinHttpOpenRequest(connect, L"POST", wPath,
                                         NULL, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE);
  if (!request) {
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  wchar_t wHeaders[1024] = L"Content-Type: application/json\r\nx-api-key: ";
  wchar_t wApiKey[256];
  MultiByteToWideChar(CP_UTF8, 0, api_key, -1, wApiKey, 256);
  wcscat(wHeaders, wApiKey);
  wcscat(wHeaders, L"\r\nanthropic-version: 2023-06-01\r\n");
  
  WinHttpAddRequestHeaders(request, wHeaders, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);
  
  DWORD bodyLen = (DWORD)strlen(json_body);
  if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                         (LPVOID)json_body, bodyLen, bodyLen, 0)) {
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  WinHttpReceiveResponse(request, NULL);
  
  DWORD status = 0;
  DWORD statusSize = sizeof(status);
  WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                     WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, 0);
  *status_code = (int)status;
  
  DWORD bytesRead = 0;
  size_t totalRead = 0;
  response[0] = '\0';
  
  while (WinHttpReadData(request, response + totalRead, 
                         (DWORD)(response_size - totalRead - 1), &bytesRead) && 
         bytesRead > 0) {
    totalRead += bytesRead;
    response[totalRead] = '\0';
    if (totalRead >= response_size - 1) break;
  }
  
  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  
  return 0;
}

static char* extract_json_value(const char *json, const char *key) {
  static char value[8192];
  char search[256];
  snprintf(search, sizeof(search), "\"%s\"", key);
  
  char *p = strstr(json, search);
  if (!p) return NULL;
  
  p = strchr(p, ':');
  if (!p) return NULL;
  p++;
  
  while (*p == ' ' || *p == '\t') p++;
  
  if (*p == '"') {
    p++;
    char *end = strchr(p, '"');
    if (end) {
      size_t len = end - p;
      if (len < sizeof(value)) {
        memcpy(value, p, len);
        value[len] = '\0';
        return value;
      }
    }
  } else if (*p == '[' || *p == '{') {
    int depth = 0;
    char *start = p;
    while (*p) {
      if (*p == '[' || *p == '{') depth++;
      else if (*p == ']' || *p == '}') depth--;
      if (depth == 0) {
        size_t len = p - start + 1;
        if (len < sizeof(value)) {
          memcpy(value, start, len);
          value[len] = '\0';
          return value;
        }
        break;
      }
      p++;
    }
  }
  
  return NULL;
}
#endif

int ccode_llm_chat(
  ccode_llm_t *llm,
  const char *system_prompt,
  const char *user_message,
  const char *tools_json,
  ccode_llm_response_t *response
) {
  if (llm == NULL || response == NULL) return -1;
  
  memset(response, 0, sizeof(*response));
  
  // No API key - use smart stub
  if (llm->config.api_key[0] == '\0') {
    llm->last_error = CCODE_LLM_ERROR_NONE;
    
    // Add user message to history
    if (user_message != NULL && strlen(user_message) > 0) {
      ccode_llm_add_message(llm, "user", user_message);
    }
    
    // Smart responses based on input
    if (strstr(user_message, "hello") || strstr(user_message, "hi")) {
      snprintf(response->content, sizeof(response->content),
               "Hello! I'm Claude Code C, ready to help!\n\n"
               "Available commands:\n"
               "  run <cmd>    - Execute shell command\n"
               "  read <file>  - Read file contents\n"
               "  list <pat>  - Find files by pattern\n"
               "  grep <pat> <file> - Search in files\n\n"
               "You can also ask me questions in plain English.\n"
               "Try something like: 'list all .c files' or 'run dir'");
    } 
    else if (strstr(user_message, "list") || strstr(user_message, "files")) {
      snprintf(response->content, sizeof(response->content),
               "I can help you list files! Try:\n"
               "  > list *.c       (C source files)\n"
               "  > list *.h       (header files)\n"
               "  > list *         (all files)");
    }
    else if (strstr(user_message, "run ") || strstr(user_message, "execute")) {
      snprintf(response->content, sizeof(response->content),
               "To run commands, use:\n"
               "  > run <command>\n\n"
               "Examples:\n"
               "  > run dir\n"
               "  > run type README.md\n"
               "  > run git status");
    }
    else if (strstr(user_message, "help")) {
      snprintf(response->content, sizeof(response->content),
               "Here are the commands I understand:\n\n"
               "Tool Commands:\n"
               "  run <cmd>       Execute shell command\n"
               "  read <file>     Read file contents\n"
               "  write <file>|<content> Write to file\n"
               "  list <pattern>  Find files (e.g., *.c, *.h)\n"
               "  grep <pattern> <file> Search in file\n\n"
               "Slash Commands:\n"
               "  /help           Show this help\n"
               "  /tools         List available tools\n"
               "  /status         Show session status\n"
               "  /clear          Clear screen\n"
               "  /quit           Exit\n\n"
               "You can also just chat with me!");
    }
    else {
      snprintf(response->content, sizeof(response->content),
               "I understand: \"%s\"\n\n"
               "I'm Claude Code C - a C-based AI assistant.\n\n"
               "You can:\n"
               "  - Run shell commands: run dir\n"
               "  - Read files: read README.md\n"
               "  - Find files: list *.c\n"
               "  - Search code: grep main app.c\n\n"
               "Configure an API key to enable full AI responses:\n"
               "  set ANTHROPIC_API_KEY=sk-ant-...\n\n"
               "What would you like to do?",
               user_message);
    }
    
    response->content_length = strlen(response->content);
    return 0;
  }
  
#ifdef _WIN32
  // Build messages JSON
  char messages_json[16384] = "[";
  
  // Add conversation history
  for (int i = 0; i < llm->message_count && i < 10; i++) {
    if (i > 0) strcat(messages_json, ",");
    char msg[4200];
    snprintf(msg, sizeof(msg), 
             "{\"role\":\"%s\",\"content\":\"%s\"}",
             llm->messages[i].role, llm->messages[i].content);
    strcat(messages_json, msg);
  }
  
  // Add current user message
  if (llm->message_count > 0 && strcmp(llm->messages[llm->message_count-1].role, "user") != 0) {
    if (llm->message_count > 0) strcat(messages_json, ",");
    char msg[4200];
    snprintf(msg, sizeof(msg),
             "{\"role\":\"user\",\"content\":\"%s\"}",
             user_message ? user_message : "");
    strcat(messages_json, msg);
  }
  strcat(messages_json, "]");
  
  // Build full request
  char json_body[20480];
  const char *sys_prompt = system_prompt ? system_prompt : 
    "You are Claude Code, a helpful AI assistant.";
  
  // Escape content for JSON
  char escaped_user[8192] = {0};
  if (user_message) {
    const char *s = user_message;
    char *d = escaped_user;
    while (*s && (size_t)(d - escaped_user) < sizeof(escaped_user) - 2) {
      if (*s == '"' || *s == '\\') *d++ = '\\';
      *d++ = *s++;
    }
    *d = '\0';
  }
  
  const char *model_name = llm->config.model_name[0] ? 
    llm->config.model_name : ccode_llm_get_model_name(llm->config.model);
  
  char api_host[256] = {0};
  char api_path[256] = {0};
  
  if (llm->config.provider == CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE) {
    if (strstr(llm->config.api_url, "deepseek.com")) {
      strcpy(api_path, "/chat/completions");
    } else if (strstr(llm->config.api_url, "dashscope")) {
      strcpy(api_path, "/chat/completions");
    } else if (strstr(llm->config.api_url, "moonshot")) {
      strcpy(api_path, "/chat/completions");
    } else {
      strcpy(api_path, "/chat/completions");
    }
    snprintf(api_host, sizeof(api_host), "%s", 
             strstr(llm->config.api_url, "://") ? 
             strstr(llm->config.api_url, "://") + 3 : llm->config.api_url);
    char *path_start = strchr(api_host, '/');
    if (path_start) *path_start = '\0';
  } else {
    strcpy(api_host, "api.anthropic.com");
    strcpy(api_path, "/v1/messages");
  }
  
  if (llm->config.provider == CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE) {
    snprintf(json_body, sizeof(json_body),
      "{"
      "\"model\":\"%s\","
      "\"max_tokens\":%d,"
      "\"temperature\":%.1f,"
      "\"messages\":["
      "{\"role\":\"system\",\"content\":\"%s\"},"
      "%s"
      "]"
      "}",
      model_name,
      llm->config.max_tokens,
      llm->config.temperature,
      sys_prompt,
      messages_json + 1);
  } else {
    snprintf(json_body, sizeof(json_body),
      "{"
      "\"model\":\"%s\","
      "\"max_tokens\":%d,"
      "\"temperature\":%.1f,"
      "\"system\":\"%s\","
      "\"messages\":%s"
      "}",
      model_name,
      llm->config.max_tokens,
      llm->config.temperature,
      sys_prompt,
      messages_json);
  }
  
  char api_response[32768];
  int status_code = 0;
  
  int rc = http_post_json(api_host, api_path,
                         llm->config.api_key,
                         json_body,
                         api_response, sizeof(api_response),
                         &status_code);
  
  if (rc != 0) {
    llm->last_error = CCODE_LLM_ERROR_NETWORK;
    snprintf(response->content, sizeof(response->content),
             "Network error calling API");
    response->content_length = strlen(response->content);
    return -1;
  }
  
  if (status_code != 200) {
    if (status_code == 401) {
      llm->last_error = CCODE_LLM_ERROR_AUTH;
    } else if (status_code == 429) {
      llm->last_error = CCODE_LLM_ERROR_RATE_LIMIT;
    } else if (status_code >= 500) {
      llm->last_error = CCODE_LLM_ERROR_SERVER;
    } else {
      llm->last_error = CCODE_LLM_ERROR_INVALID_REQUEST;
    }
    
    // Try to extract error message
    char *error_msg = extract_json_value(api_response, "error");
    if (error_msg) {
      snprintf(response->content, sizeof(response->content),
               "API Error (%d): %s", status_code, error_msg);
    } else {
      snprintf(response->content, sizeof(response->content),
               "API returned status %d", status_code);
    }
    response->content_length = strlen(response->content);
    return -1;
  }
  
  // Parse response - handle both Anthropic and OpenAI-compatible formats
  char *content = NULL;
  
  if (llm->config.provider == CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE) {
    char *choices = strstr(api_response, "\"choices\"");
    if (choices) {
      char *msg = strstr(choices, "\"message\"");
      if (msg) {
        content = extract_json_value(msg, "content");
      }
    }
    if (!content) {
      char *delta = strstr(choices, "\"delta\"");
      if (delta) {
        content = extract_json_value(delta, "content");
      }
    }
  } else {
    content = extract_json_value(api_response, "content");
  }
  
  if (content && *content) {
    strncpy(response->content, content, sizeof(response->content) - 1);
    response->content_length = strlen(response->content);
  } else {
    snprintf(response->content, sizeof(response->content), 
             "Failed to parse response. Raw: %.500s...", api_response);
    response->content_length = strlen(response->content);
  }
  
  // Add assistant response to history
  if (response->content_length > 0) {
    ccode_llm_add_message(llm, "assistant", response->content);
  }
  
  // Extract usage if available
  char *usage = strstr(api_response, "\"usage\"");
  if (usage) {
    char *input_tokens = extract_json_value(usage, "prompt_tokens");
    if (input_tokens) response->input_tokens = atoi(input_tokens);
    char *output_tokens = extract_json_value(usage, "completion_tokens");
    if (output_tokens) response->output_tokens = atoi(output_tokens);
  }
  
  llm->last_error = CCODE_LLM_ERROR_NONE;
  return 0;
#endif
}

#ifdef _WIN32
typedef struct {
  void (*callback)(const char *text, size_t len, void *user_data);
  void *user_data;
} stream_callback_data_t;

static void stream_text_callback(const char *text, size_t len, void *user_data) {
  stream_callback_data_t *data = (stream_callback_data_t *)user_data;
  if (data && data->callback) {
    data->callback(text, len, data->user_data);
  }
}

static void handle_stream_event(const ccode_stream_event_t *event, void *user_data) {
  char **accumulated = (char **)user_data;
  if (event->type == CCODE_STREAM_EVENT_TEXT && event->delta_length > 0) {
    size_t current_len = strlen(*accumulated);
    if (current_len + event->delta_length < CCODE_LLM_MAX_RESPONSE - 1) {
      strncat(*accumulated, event->delta_text, event->delta_length);
    }
  }
}

int ccode_llm_chat_stream(
  ccode_llm_t *llm,
  const char *system_prompt,
  const char *user_message,
  const char *tools_json,
  ccode_llm_stream_cb callback,
  void *user_data,
  ccode_llm_response_t *response
) {
  if (llm == NULL) return -1;
  if (response) memset(response, 0, sizeof(*response));
  
  if (llm->config.api_key[0] == '\0') {
    llm->last_error = CCODE_LLM_ERROR_NONE;
    if (callback) {
      const char *stub_response = "I'm in stub mode. Set ANTHROPIC_API_KEY to enable streaming.\n";
      callback(stub_response, strlen(stub_response), user_data);
    }
    return 0;
  }
  
  wchar_t wHost[256];
  MultiByteToWideChar(CP_UTF8, 0, "api.anthropic.com", -1, wHost, 256);
  
  HINTERNET session = WinHttpOpen(L"ClaudeCodeC/1.0",
                                   WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                   WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) return -1;
  
  HINTERNET connect = WinHttpConnect(session, wHost, 443, 0);
  if (!connect) {
    WinHttpCloseHandle(session);
    return -1;
  }
  
  wchar_t wPath[512];
  MultiByteToWideChar(CP_UTF8, 0, "/v1/messages", -1, wPath, 512);
  
  HINTERNET request = WinHttpOpenRequest(connect, L"POST", wPath,
                                         NULL, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE);
  if (!request) {
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  wchar_t wHeaders[1024] = L"Content-Type: application/json\r\nx-api-key: ";
  wchar_t wApiKey[256];
  MultiByteToWideChar(CP_UTF8, 0, llm->config.api_key, -1, wApiKey, 256);
  wcscat(wHeaders, wApiKey);
  wcscat(wHeaders, L"\r\nanthropic-version: 2023-06-01\r\n");
  
  WinHttpAddRequestHeaders(request, wHeaders, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);
  
  char messages_json[16384] = "[";
  for (int i = 0; i < llm->message_count && i < 10; i++) {
    if (i > 0) strcat(messages_json, ",");
    char msg[4200];
    snprintf(msg, sizeof(msg), "{\"role\":\"%s\",\"content\":\"%s\"}",
             llm->messages[i].role, llm->messages[i].content);
    strcat(messages_json, msg);
  }
  if (llm->message_count == 0 || strcmp(llm->messages[llm->message_count-1].role, "user") != 0) {
    if (llm->message_count > 0) strcat(messages_json, ",");
    char msg[4200];
    snprintf(msg, sizeof(msg), "{\"role\":\"user\",\"content\":\"%s\"}",
             user_message ? user_message : "");
    strcat(messages_json, msg);
  }
  strcat(messages_json, "]");
  
  char escaped_user[8192] = {0};
  if (user_message) {
    const char *s = user_message;
    char *d = escaped_user;
    while (*s && (size_t)(d - escaped_user) < sizeof(escaped_user) - 2) {
      if (*s == '"' || *s == '\\') *d++ = '\\';
      *d++ = *s++;
    }
    *d = '\0';
  }
  
  char json_body[20480];
  const char *sys_prompt = system_prompt ? system_prompt : "You are Claude Code, a helpful AI assistant.";
  snprintf(json_body, sizeof(json_body),
    "{\"model\":\"%s\",\"max_tokens\":%d,\"temperature\":%.1f,\"stream\":true,\"system\":\"%s\",\"messages\":%s}",
    ccode_llm_get_model_name(llm->config.model),
    llm->config.max_tokens,
    llm->config.temperature,
    sys_prompt,
    messages_json);
  
  DWORD bodyLen = (DWORD)strlen(json_body);
  if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                         (LPVOID)json_body, bodyLen, bodyLen, 0)) {
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  WinHttpReceiveResponse(request, NULL);
  
  DWORD status = 0;
  DWORD statusSize = sizeof(status);
  WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                     WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, 0);
  
  if (status != 200) {
    if (status == 401) llm->last_error = CCODE_LLM_ERROR_AUTH;
    else if (status == 429) llm->last_error = CCODE_LLM_ERROR_RATE_LIMIT;
    else if (status >= 500) llm->last_error = CCODE_LLM_ERROR_SERVER;
    else llm->last_error = CCODE_LLM_ERROR_INVALID_REQUEST;
    
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  ccode_stream_t *stream = ccode_stream_create(NULL, NULL);
  if (!stream) {
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  stream_callback_data_t cb_data = { callback, user_data };
  ccode_stream_set_text_callback(stream, stream_text_callback, &cb_data);
  
  char accumulated[CCODE_LLM_MAX_RESPONSE] = {0};
  char *accum_ptr = accumulated;
  ccode_stream_set_text_callback(stream, handle_stream_event, &accum_ptr);
  
  char chunk_buf[4096];
  DWORD bytesRead = 0;
  
  while (WinHttpReadData(request, chunk_buf, sizeof(chunk_buf) - 1, &bytesRead) && bytesRead > 0) {
    ccode_stream_process_chunk(stream, chunk_buf, bytesRead);
  }
  
  ccode_stream_finalize(stream);
  ccode_stream_destroy(stream);
  
  if (response) {
    strncpy(response->content, accumulated, sizeof(response->content) - 1);
    response->content_length = strlen(accumulated);
  }
  
  if (accumulated[0] != '\0') {
    ccode_llm_add_message(llm, "assistant", accumulated);
  }
  
  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  
  llm->last_error = CCODE_LLM_ERROR_NONE;
  return 0;
}
#else
int ccode_llm_chat_stream(
  ccode_llm_t *llm,
  const char *system_prompt,
  const char *user_message,
  const char *tools_json,
  ccode_llm_stream_cb callback,
  void *user_data,
  ccode_llm_response_t *response
) {
  (void)llm; (void)system_prompt; (void)user_message; (void)tools_json;
  (void)callback; (void)user_data;
  if (response) {
    memset(response, 0, sizeof(*response));
    strcpy(response->content, "Streaming requires Windows");
    response->content_length = strlen(response->content);
  }
  return -1;
}
#endif