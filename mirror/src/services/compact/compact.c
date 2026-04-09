#include "compact.h"

#include "ccode/utils/stddefs.h"

#include "transcript.h"

static ccode_compact_config_t g_compact_config = {
  .min_tokens = 10000,
  .min_text_block_messages = 5,
  .max_tokens = 40000,
  .auto_compact_threshold = 150000,
  .auto_compact_enabled = true,
  .session_memory_compact_enabled = false
};

static ccode_compact_error_t g_last_error = CCODE_COMPACT_ERROR_NONE;

static ccode_compact_progress_callback_t g_progress_callback = NULL;
static void *g_progress_user_data = NULL;

static const char *g_error_messages[] = {
  "None",
  "Not enough messages to compact.",
  "Conversation too long. Press esc twice to go up a few messages and try again.",
  "API Error: Request was aborted.",
  "Compaction interrupted. This may be due to network issues — please try again.",
  "Failed to generate conversation summary - response did not contain valid text content",
  "API Error"
};

void ccode_compact_init(void) {
  g_last_error = CCODE_COMPACT_ERROR_NONE;
}

void ccode_compact_shutdown(void) {
  g_progress_callback = NULL;
  g_progress_user_data = NULL;
}

void ccode_compact_set_config(const ccode_compact_config_t *config) {
  if (config) {
    g_compact_config = *config;
  }
}

void ccode_compact_get_config(ccode_compact_config_t *config) {
  if (config) {
    *config = g_compact_config;
  }
}

ccode_compact_error_t ccode_compact_get_error(void) {
  return g_last_error;
}

const char *ccode_compact_error_message(ccode_compact_error_t error) {
  if (error >= 0 && error < sizeof(g_error_messages) / sizeof(g_error_messages[0])) {
    return g_error_messages[error];
  }
  return "Unknown error";
}

bool ccode_should_auto_compact(
  uint32_t token_usage,
  const char *model,
  const char *query_source
) {
  if (!g_compact_config.auto_compact_enabled) {
    return false;
  }

  if (!model) {
    return false;
  }

  if (query_source) {
    if (strcmp(query_source, "session_memory") == 0 ||
        strcmp(query_source, "compact") == 0) {
      return false;
    }
  }

  uint32_t threshold = ccode_get_auto_compact_threshold(model);
  return token_usage >= threshold;
}

uint32_t ccode_get_auto_compact_threshold(const char *model) {
  if (!model) {
    return g_compact_config.auto_compact_threshold;
  }

  return g_compact_config.auto_compact_threshold;
}

ccode_token_warning_state_t ccode_calculate_token_warning_state(
  uint32_t token_usage,
  const char *model
) {
  ccode_token_warning_state_t state = {0};
  
  uint32_t threshold = g_compact_config.auto_compact_enabled 
    ? g_compact_config.auto_compact_threshold 
    : 150000;
  
  if (threshold > 0) {
    state.percent_left = (int)((((int64_t)threshold - (int64_t)token_usage) / (int64_t)threshold) * 100);
    if (state.percent_left < 0) state.percent_left = 0;
  }
  
  uint32_t warning_threshold = threshold - COMPACT_WARNING_THRESHOLD_BUFFER_TOKENS;
  uint32_t error_threshold = threshold - COMPACT_ERROR_THRESHOLD_BUFFER_TOKENS;
  
  state.is_above_warning_threshold = (token_usage >= warning_threshold);
  state.is_above_error_threshold = (token_usage >= error_threshold);
  state.is_above_auto_compact_threshold = 
    g_compact_config.auto_compact_enabled && 
    (token_usage >= g_compact_config.auto_compact_threshold);
  state.is_at_blocking_limit = (token_usage >= threshold - COMPACT_MANUAL_COMPACT_BUFFER_TOKENS);
  
  return state;
}

bool ccode_is_auto_compact_enabled(void) {
  return g_compact_config.auto_compact_enabled;
}

void ccode_compact_set_progress_callback(
  ccode_compact_progress_callback_t callback,
  void *user_data
) {
  g_progress_callback = callback;
  g_progress_user_data = user_data;
}

static void ccode_compact_emit_progress(
  ccode_compact_progress_type_t type,
  const char *hook_type
) {
  if (g_progress_callback) {
    ccode_compact_progress_t progress = {0};
    progress.type = type;
    if (hook_type) {
      strncpy(progress.hook_type, hook_type, sizeof(progress.hook_type) - 1);
    }
    g_progress_callback(&progress, g_progress_user_data);
  }
}