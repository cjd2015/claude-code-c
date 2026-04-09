#ifndef CCODE_SERVICES_SESSION_MEMORY_COMPACT_H
#define CCODE_SERVICES_SESSION_MEMORY_COMPACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "compact.h"

#define CCODE_SM_COMPACT_DEFAULT_MIN_TOKENS 10000
#define CCODE_SM_COMPACT_DEFAULT_MIN_TEXT_BLOCK_MESSAGES 5
#define CCODE_SM_COMPACT_DEFAULT_MAX_TOKENS 40000

typedef struct ccode_sm_compact_config {
  uint32_t min_tokens;
  uint32_t min_text_block_messages;
  uint32_t max_tokens;
} ccode_sm_compact_config_t;

bool ccode_sm_compact_is_enabled(void);

void ccode_sm_compact_set_config(const ccode_sm_compact_config_t *config);
void ccode_sm_compact_get_config(ccode_sm_compact_config_t *config);
void ccode_sm_compact_reset_config(void);

bool ccode_has_text_blocks(const compact_message_t *message);
bool ccode_has_tool_result_ids(const compact_message_t *message, const char **ids, size_t id_count);
bool ccode_has_tool_use_with_ids(const compact_message_t *message, const char **ids, size_t id_count);

int ccode_adjust_index_to_preserve_api_invariants(
  compact_message_t **messages,
  size_t message_count,
  int start_index
);

int ccode_calculate_messages_to_keep_index(
  compact_message_t **messages,
  size_t message_count,
  int last_summarized_index
);

#endif