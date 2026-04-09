#ifndef CCODE_SERVICES_API_MICROCOMPACT_H
#define CCODE_SERVICES_API_MICROCOMPACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CCODE_API_MICROCOMPACT_DEFAULT_MAX_INPUT_TOKENS 180000
#define CCODE_API_MICROCOMPACT_DEFAULT_TARGET_INPUT_TOKENS 40000

typedef enum ccode_context_edit_strategy_type {
  CCODE_CONTEXT_EDIT_CLEAR_TOOL_USES_20250919 = 0,
  CCODE_CONTEXT_EDIT_CLEAR_THINKING_20251015 = 1
} ccode_context_edit_strategy_type_t;

typedef enum ccode_trigger_type {
  CCODE_TRIGGER_INPUT_TOKENS = 0
} ccode_trigger_type_t;

typedef enum ccode_keep_type {
  CCODE_KEEP_TOOL_USES = 0,
  CCODE_KEEP_THINKING_TURNS = 1
} ccode_keep_type_t;

typedef struct ccode_context_edit_strategy_clear_tool_uses {
  ccode_context_edit_strategy_type_t type;
  ccode_trigger_type_t trigger_type;
  uint32_t trigger_value;
  ccode_keep_type_t keep_type;
  uint32_t keep_value;
  bool clear_tool_inputs;
  char **clear_tool_inputs_list;
  size_t clear_tool_inputs_count;
  char **exclude_tools_list;
  size_t exclude_tools_count;
  bool clear_at_least;
  uint32_t clear_at_least_value;
} ccode_context_edit_strategy_clear_tool_uses_t;

typedef struct ccode_context_edit_strategy_clear_thinking {
  ccode_context_edit_strategy_type_t type;
  ccode_keep_type_t keep_type;
  uint32_t keep_value;
  bool keep_all;
} ccode_context_edit_strategy_clear_thinking_t;

typedef union ccode_context_edit_strategy_data {
  ccode_context_edit_strategy_clear_tool_uses_t clear_tool_uses;
  ccode_context_edit_strategy_clear_thinking_t clear_thinking;
} ccode_context_edit_strategy_data_t;

typedef struct ccode_context_edit_strategy {
  ccode_context_edit_strategy_type_t type;
  ccode_context_edit_strategy_data_t data;
} ccode_context_edit_strategy_t;

typedef struct ccode_context_management_config {
  ccode_context_edit_strategy_t *edits;
  size_t edit_count;
} ccode_context_management_config_t;

ccode_context_management_config_t *ccode_get_api_context_management(
  bool has_thinking,
  bool is_redact_thinking_active,
  bool clear_all_thinking
);

void ccode_context_management_config_free(ccode_context_management_config_t *config);

#endif