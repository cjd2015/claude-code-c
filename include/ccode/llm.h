#ifndef CCODE_LLM_H
#define CCODE_LLM_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_LLM_MAX_MODEL_NAME 64
#define CCODE_LLM_MAX_API_KEY 128
#define CCODE_LLM_MAX_RESPONSE 16384

typedef enum {
  CCODE_LLM_ERROR_NONE = 0,
  CCODE_LLM_ERROR_NETWORK,
  CCODE_LLM_ERROR_AUTH,
  CCODE_LLM_ERROR_RATE_LIMIT,
  CCODE_LLM_ERROR_INVALID_REQUEST,
  CCODE_LLM_ERROR_SERVER,
  CCODE_LLM_ERROR_TIMEOUT,
  CCODE_LLM_ERROR_UNKNOWN
} ccode_llm_error_t;

typedef enum {
  CCODE_LLM_MODEL_CLAUDE_3_5_SONNET = 0,
  CCODE_LLM_MODEL_CLAUDE_3_OPUS,
  CCODE_LLM_MODEL_CLAUDE_3_HAIKU,
  CCODE_LLM_MODEL_CLAUDE_3_5_HAIKU
} ccode_llm_model_t;

typedef enum {
  CCODE_LLM_PROVIDER_ANTHROPIC = 0,
  CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE
} ccode_llm_provider_t;

typedef struct {
  ccode_llm_model_t model;
  char model_name[CCODE_LLM_MAX_MODEL_NAME];
  char api_key[CCODE_LLM_MAX_API_KEY];
  char api_url[256];
  ccode_llm_provider_t provider;
  int max_tokens;
  double temperature;
  bool stream;
} ccode_llm_config_t;

typedef struct {
  char content[CCODE_LLM_MAX_RESPONSE];
  size_t content_length;
  int input_tokens;
  int output_tokens;
  bool stop_reason;
} ccode_llm_response_t;

typedef struct ccode_llm ccode_llm_t;

typedef void (*ccode_llm_stream_callback_fn)(const char*, size_t, void*);

ccode_llm_t *ccode_llm_create(void);
void ccode_llm_destroy(ccode_llm_t *llm);

int ccode_llm_init(ccode_llm_t *llm, const ccode_llm_config_t *config);
int ccode_llm_set_api_key(ccode_llm_t *llm, const char *api_key);
int ccode_llm_set_model(ccode_llm_t *llm, ccode_llm_model_t model);
int ccode_llm_set_model_name(ccode_llm_t *llm, const char *model_name);
int ccode_llm_set_api_url(ccode_llm_t *llm, const char *api_url);
int ccode_llm_set_provider(ccode_llm_t *llm, ccode_llm_provider_t provider);

int ccode_llm_chat(
  ccode_llm_t *llm,
  const char *system_prompt,
  const char *user_message,
  const char *tools_json,
  ccode_llm_response_t *response
);

int ccode_llm_chat_stream(
  ccode_llm_t *llm,
  const char *system_prompt,
  const char *user_message,
  const char *tools_json,
  ccode_llm_stream_callback_fn callback,
  void *user_data,
  ccode_llm_response_t *response
);

void ccode_llm_add_message(ccode_llm_t *llm, const char *role, const char *content);
void ccode_llm_clear_history(ccode_llm_t *llm);
int ccode_llm_get_message_count(ccode_llm_t *llm);

const char *ccode_llm_error_string(ccode_llm_error_t error);
ccode_llm_error_t ccode_llm_get_last_error(ccode_llm_t *llm);

const char *ccode_llm_get_model_name(ccode_llm_model_t model);
int ccode_llm_has_api_key(ccode_llm_t *llm);

#endif
