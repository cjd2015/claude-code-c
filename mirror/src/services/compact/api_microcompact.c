#include "api_microcompact.h"

#include "ccode/utils/stddefs.h"

static const char *CLEARABLE_TOOL_RESULTS[] = {
  "Bash",
  "Shell", 
  "Glob",
  "Grep",
  "WebFetch",
  "WebSearch"
};

static const char *CLEARABLE_TOOL_USES[] = {
  "Edit",
  "Write",
  "NotebookEdit"
};

static size_t count_tool_names(const char **tools) {
  size_t count = 0;
  while (tools && tools[count]) {
    count++;
  }
  return count;
}

ccode_context_management_config_t *ccode_get_api_context_management(
  bool has_thinking,
  bool is_redact_thinking_active,
  bool clear_all_thinking
) {
  ccode_context_management_config_t *config = 
    (ccode_context_management_config_t *)calloc(1, sizeof(ccode_context_management_config_t));
  
  if (!config) {
    return NULL;
  }
  
  config->edits = (ccode_context_edit_strategy_t *)calloc(2, sizeof(ccode_context_edit_strategy_t));
  if (!config->edits) {
    free(config);
    return NULL;
  }
  
  size_t edit_count = 0;
  
  if (has_thinking && !is_redact_thinking_active) {
    ccode_context_edit_strategy_t *strategy = &config->edits[edit_count];
    strategy->type = CCODE_CONTEXT_EDIT_CLEAR_THINKING_20251015;
    strategy->data.clear_thinking.keep_type = CCODE_KEEP_THINKING_TURNS;
    strategy->data.clear_thinking.keep_value = clear_all_thinking ? 1 : 0;
    strategy->data.clear_thinking.keep_all = !clear_all_thinking;
    edit_count++;
  }
  
  config->edit_count = edit_count;
  
  if (config->edit_count == 0) {
    free(config->edits);
    free(config);
    return NULL;
  }
  
  return config;
}

void ccode_context_management_config_free(ccode_context_management_config_t *config) {
  if (config) {
    if (config->edits) {
      for (size_t i = 0; i < config->edit_count; i++) {
        ccode_context_edit_strategy_t *strategy = &config->edits[i];
        if (strategy->type == CCODE_CONTEXT_EDIT_CLEAR_TOOL_USES_20250919) {
          if (strategy->data.clear_tool_uses.clear_tool_inputs_list) {
            free(strategy->data.clear_tool_uses.clear_tool_inputs_list);
          }
          if (strategy->data.clear_tool_uses.exclude_tools_list) {
            free(strategy->data.clear_tool_uses.exclude_tools_list);
          }
        }
      }
      free(config->edits);
    }
    free(config);
  }
}