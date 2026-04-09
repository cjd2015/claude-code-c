#ifndef CCODE_SERVICES_MICROCOMPACT_H
#define CCODE_SERVICES_MICROCOMPACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "compact.h"

#define CCODE_MICROCOMPACT_MAX_TOOL_RESULT_TOKENS 2000
#define CCODE_MICROCOMPACT_DEFAULT_GAP_THRESHOLD_MINUTES 30
#define CCODE_MICROCOMPACT_DEFAULT_KEEP_RECENT 3
#define CCODE_MICROCOMPACT_MAX_CONSECUTIVE_FAILURES 3

#define CCODE_TIME_BASED_MC_CLEARED_MESSAGE "[Old tool result content cleared]"

typedef struct ccode_time_based_mc_config {
  bool enabled;
  uint32_t gap_threshold_minutes;
  uint32_t keep_recent;
} ccode_time_based_mc_config_t;

typedef struct ccode_pending_cache_edits {
  bool is_auto;
  char **deleted_tool_ids;
  size_t deleted_tool_id_count;
  uint32_t baseline_cache_deleted_tokens;
} ccode_pending_cache_edits_t;

typedef struct ccode_microcompact_result {
  compact_message_t **messages;
  size_t message_count;
  ccode_pending_cache_edits_t *pending_cache_edits;
} ccode_microcompact_result_t;

void ccode_microcompact_init(void);
void ccode_microcompact_shutdown(void);
void ccode_microcompact_reset_state(void);

void ccode_microcompact_get_time_based_config(ccode_time_based_mc_config_t *config);
void ccode_microcompact_set_time_based_config(const ccode_time_based_mc_config_t *config);

bool ccode_is_main_thread_source(const char *query_source);

typedef struct ccode_time_based_trigger_result {
  bool should_fire;
  uint32_t gap_minutes;
  ccode_time_based_mc_config_t config;
} ccode_time_based_trigger_result_t;

ccode_time_based_trigger_result_t ccode_evaluate_time_based_trigger(
  compact_message_t **messages,
  size_t message_count,
  const char *query_source
);

ccode_microcompact_result_t *ccode_microcompact_messages(
  compact_message_t **messages,
  size_t message_count,
  const char *query_source
);

ccode_pending_cache_edits_t *ccode_consume_pending_cache_edits(void);

uint32_t ccode_estimate_message_tokens(compact_message_t **messages, size_t message_count);
void ccode_microcompact_result_free(ccode_microcompact_result_t *result);

#endif