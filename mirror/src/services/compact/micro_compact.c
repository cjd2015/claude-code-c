#include "micro_compact.h"

#include "ccode/utils/stddefs.h"

#include "transcript.h"

static ccode_time_based_mc_config_t g_time_based_config = {
  .enabled = false,
  .gap_threshold_minutes = CCODE_MICROCOMPACT_DEFAULT_GAP_THRESHOLD_MINUTES,
  .keep_recent = CCODE_MICROCOMPACT_DEFAULT_KEEP_RECENT
};

static ccode_pending_cache_edits_t *g_pending_cache_edits = NULL;

void ccode_microcompact_init(void) {
}

void ccode_microcompact_shutdown(void) {
  if (g_pending_cache_edits) {
    for (size_t i = 0; i < g_pending_cache_edits->deleted_tool_id_count; i++) {
      free(g_pending_cache_edits->deleted_tool_ids[i]);
    }
    free(g_pending_cache_edits->deleted_tool_ids);
    free(g_pending_cache_edits);
    g_pending_cache_edits = NULL;
  }
}

void ccode_microcompact_reset_state(void) {
  if (g_pending_cache_edits) {
    for (size_t i = 0; i < g_pending_cache_edits->deleted_tool_id_count; i++) {
      free(g_pending_cache_edits->deleted_tool_ids[i]);
    }
    free(g_pending_cache_edits->deleted_tool_ids);
    free(g_pending_cache_edits);
    g_pending_cache_edits = NULL;
  }
}

void ccode_microcompact_get_time_based_config(ccode_time_based_mc_config_t *config) {
  if (config) {
    *config = g_time_based_config;
  }
}

void ccode_microcompact_set_time_based_config(const ccode_time_based_mc_config_t *config) {
  if (config) {
    g_time_based_config = *config;
  }
}

bool ccode_is_main_thread_source(const char *query_source) {
  if (!query_source) {
    return true;
  }
  return strncmp(query_source, "repl_main_thread", 13) == 0;
}

ccode_time_based_trigger_result_t ccode_evaluate_time_based_trigger(
  ccode_message_t **messages,
  size_t message_count,
  const char *query_source
) {
  ccode_time_based_trigger_result_t result = {0};
  result.should_fire = false;
  
  if (!g_time_based_config.enabled) {
    return result;
  }
  
  if (!ccode_is_main_thread_source(query_source)) {
    return result;
  }
  
  if (!messages || message_count == 0) {
    return result;
  }
  
  ccode_message_t *last_assistant = NULL;
  for (size_t i = message_count; i > 0; i--) {
    if (messages[i - 1]->role == CCODE_MESSAGE_ROLE_ASSISTANT) {
      last_assistant = messages[i - 1];
      break;
    }
  }
  
  if (!last_assistant) {
    return result;
  }
  
  result.gap_minutes = 0;
  result.config = g_time_based_config;
  
  if (result.gap_minutes >= g_time_based_config.gap_threshold_minutes) {
    result.should_fire = true;
  }
  
  return result;
}

static int compare_tool_ids(const void *a, const void *b) {
  return strcmp(*(const char **)a, *(const char **)b);
}

static char **collect_compactable_tool_ids(
  ccode_message_t **messages,
  size_t message_count,
  size_t *out_count
) {
  if (out_count) *out_count = 0;
  
  char **ids = NULL;
  size_t capacity = 0;
  size_t count = 0;
  
  for (size_t i = 0; i < message_count; i++) {
    ccode_message_t *msg = messages[i];
    if (!msg || msg->role != CCODE_MESSAGE_ROLE_ASSISTANT) {
      continue;
    }
  }
  
  if (out_count) *out_count = count;
  return ids;
}

ccode_microcompact_result_t *ccode_microcompact_messages(
  ccode_message_t **messages,
  size_t message_count,
  const char *query_source
) {
  ccode_time_based_trigger_result_t trigger = ccode_evaluate_time_based_trigger(
    messages,
    message_count,
    query_source
  );
  
  if (trigger.should_fire) {
    ccode_microcompact_result_t *result = 
      (ccode_microcompact_result_t *)calloc(1, sizeof(ccode_microcompact_result_t));
    
    if (result) {
      result->messages = messages;
      result->message_count = message_count;
    }
    
    return result;
  }
  
  ccode_microcompact_result_t *result = 
    (ccode_microcompact_result_t *)calloc(1, sizeof(ccode_microcompact_result_t));
  
  if (result) {
    result->messages = messages;
    result->message_count = message_count;
  }
  
  return result;
}

ccode_pending_cache_edits_t *ccode_consume_pending_cache_edits(void) {
  ccode_pending_cache_edits_t *edits = g_pending_cache_edits;
  g_pending_cache_edits = NULL;
  return edits;
}

static size_t estimate_text_tokens(const char *text) {
  if (!text) return 0;
  size_t len = strlen(text);
  return (len + 3) / 4;
}

uint32_t ccode_estimate_message_tokens(
  ccode_message_t **messages, 
  size_t message_count
) {
  uint32_t total = 0;
  
  for (size_t i = 0; i < message_count; i++) {
    ccode_message_t *msg = messages[i];
    if (!msg || (!msg->content)) {
      continue;
    }
    
    total += (uint32_t)estimate_text_tokens(msg->content);
  }
  
  return (total * 4) / 3;
}

void ccode_microcompact_result_free(ccode_microcompact_result_t *result) {
  if (result) {
    if (result->pending_cache_edits) {
      for (size_t i = 0; i < result->pending_cache_edits->deleted_tool_id_count; i++) {
        free(result->pending_cache_edits->deleted_tool_ids[i]);
      }
      free(result->pending_cache_edits->deleted_tool_ids);
      free(result->pending_cache_edits);
    }
    free(result);
  }
}