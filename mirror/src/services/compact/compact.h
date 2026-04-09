#ifndef CCODE_SERVICES_COMPACT_H
#define CCODE_SERVICES_COMPACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "transcript.h"

#define COMPACT_POST_COMPACT_MAX_FILES_TO_RESTORE 5
#define COMPACT_POST_COMPACT_TOKEN_BUDGET 50000
#define COMPACT_POST_COMPACT_MAX_TOKENS_PER_FILE 5000
#define COMPACT_POST_COMPACT_MAX_TOKENS_PER_SKILL 5000
#define COMPACT_POST_COMPACT_SKILLS_TOKEN_BUDGET 25000
#define COMPACT_MAX_OUTPUT_TOKENS_FOR_SUMMARY 20000
#define COMPACT_AUTOCOMPACT_BUFFER_TOKENS 13000
#define COMPACT_WARNING_THRESHOLD_BUFFER_TOKENS 20000
#define COMPACT_ERROR_THRESHOLD_BUFFER_TOKENS 20000
#define COMPACT_MANUAL_COMPACT_BUFFER_TOKENS 3000
#define COMPACT_MAX_PTL_RETRIES 3
#define COMPACT_MAX_COMPACT_STREAMING_RETRIES 2

typedef enum ccode_compact_direction {
  CCODE_COMPACT_DIRECTION_FROM = 0,
  CCODE_COMPACT_DIRECTION_UP_TO = 1
} ccode_compact_direction_t;

typedef enum ccode_compaction_trigger {
  CCODE_COMPACTION_TRIGGER_AUTO = 0,
  CCODE_COMPACTION_TRIGGER_MANUAL = 1
} ccode_compaction_trigger_t;

typedef enum ccode_compact_error {
  CCODE_COMPACT_ERROR_NONE = 0,
  CCODE_COMPACT_ERROR_NOT_ENOUGH_MESSAGES = 1,
  CCODE_COMPACT_ERROR_PROMPT_TOO_LONG = 2,
  CCODE_COMPACT_ERROR_USER_ABORT = 3,
  CCODE_COMPACT_ERROR_INCOMPLETE_RESPONSE = 4,
  CCODE_COMPACT_ERROR_NO_SUMMARY = 5,
  CCODE_COMPACT_ERROR_API_ERROR = 6
} ccode_compact_error_t;

typedef struct ccode_compact_result {
  compact_message_t *boundary_marker;
  compact_message_t **summary_messages;
  size_t summary_message_count;
  compact_message_t **attachments;
  size_t attachment_count;
  compact_message_t **hook_results;
  size_t hook_result_count;
  compact_message_t **messages_to_keep;
  size_t messages_to_keep_count;
  char *user_display_message;
  uint32_t pre_compact_token_count;
  uint32_t post_compact_token_count;
  uint32_t true_post_compact_token_count;
  uint32_t compaction_input_tokens;
  uint32_t compaction_output_tokens;
  uint32_t compaction_cache_read_tokens;
  uint32_t compaction_cache_creation_tokens;
  uint32_t compaction_total_tokens;
} ccode_compact_result_t;

typedef struct ccode_compact_config {
  uint32_t min_tokens;
  uint32_t min_text_block_messages;
  uint32_t max_tokens;
  uint32_t auto_compact_threshold;
  bool auto_compact_enabled;
  bool session_memory_compact_enabled;
} ccode_compact_config_t;

void ccode_compact_init(void);
void ccode_compact_shutdown(void);

void ccode_compact_set_config(const ccode_compact_config_t *config);
void ccode_compact_get_config(ccode_compact_config_t *config);

ccode_compact_error_t ccode_compact_get_error(void);
const char *ccode_compact_error_message(ccode_compact_error_t error);

bool ccode_should_auto_compact(
  uint32_t token_usage,
  const char *model,
  const char *query_source
);

uint32_t ccode_get_auto_compact_threshold(const char *model);

typedef struct ccode_token_warning_state {
  int percent_left;
  bool is_above_warning_threshold;
  bool is_above_error_threshold;
  bool is_above_auto_compact_threshold;
  bool is_at_blocking_limit;
} ccode_token_warning_state_t;

ccode_token_warning_state_t ccode_calculate_token_warning_state(
  uint32_t token_usage,
  const char *model
);

bool ccode_is_auto_compact_enabled(void);

typedef enum ccode_compact_progress_type {
  CCODE_COMPACT_PROGRESS_HOOKS_START = 0,
  CCODE_COMPACT_PROGRESS_COMPACT_START = 1,
  CCODE_COMPACT_PROGRESS_COMPACT_END = 2
} ccode_compact_progress_type_t;

typedef struct ccode_compact_progress {
  ccode_compact_progress_type_t type;
  char hook_type[32];
} ccode_compact_progress_t;

typedef void (*ccode_compact_progress_callback_t)(
  const ccode_compact_progress_t *progress,
  void *user_data
);

void ccode_compact_set_progress_callback(
  ccode_compact_progress_callback_t callback,
  void *user_data
);

#endif