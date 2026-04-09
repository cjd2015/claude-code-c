#ifndef CCODE_TOOL_HOOKS_H
#define CCODE_TOOL_HOOKS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "tool_service.h"

typedef struct ccode_hook_context {
    char* tool_name;
    char* tool_use_id;
    void* tool_input;
    ccode_tool_use_context_t* tool_use_context;
    char* permission_mode;
    void* abort_signal;
} ccode_hook_context_t;

typedef enum ccode_hook_event {
    CCODE_HOOK_EVENT_PRE_TOOL_USE = 0,
    CCODE_HOOK_EVENT_POST_TOOL_USE,
    CCODE_HOOK_EVENT_POST_TOOL_USE_FAILURE,
    CCODE_HOOK_EVENT_PRE_TOOL_USE_FAILURE
} ccode_hook_event_t;

typedef struct ccode_hook_info {
    char* hook_name;
    ccode_hook_event_t event;
    bool is_blocking;
} ccode_hook_info_t;

ccode_hook_result_t* ccode_hook_result_create(void);
void ccode_hook_result_destroy(ccode_hook_result_t* result);

int ccode_execute_pre_tool_hooks(
    const char* tool_name,
    const char* tool_use_id,
    void* processed_input,
    ccode_tool_use_context_t* tool_use_context,
    const char* permission_mode,
    void* abort_signal,
    ccode_hook_result_t** results,
    size_t* result_count
);

int ccode_execute_post_tool_hooks(
    const char* tool_name,
    const char* tool_use_id,
    void* tool_input,
    void* tool_output,
    ccode_tool_use_context_t* tool_use_context,
    const char* permission_mode,
    void* abort_signal,
    ccode_hook_result_t** results,
    size_t* result_count
);

int ccode_execute_post_tool_use_failure_hooks(
    const char* tool_name,
    const char* tool_use_id,
    void* processed_input,
    const char* error,
    ccode_tool_use_context_t* tool_use_context,
    bool is_interrupt,
    const char* permission_mode,
    void* abort_signal,
    ccode_hook_result_t** results,
    size_t* result_count
);

ccode_hook_result_t** ccode_run_post_tool_use_hooks(
    ccode_tool_use_context_t* tool_use_context,
    ccode_tool_t* tool,
    const char* tool_use_id,
    const char* message_id,
    void* tool_input,
    void* tool_response,
    const char* request_id,
    ccode_mcp_server_type_t mcp_server_type,
    const char* mcp_server_base_url,
    size_t* result_count
);

ccode_hook_result_t** ccode_run_post_tool_use_failure_hooks(
    ccode_tool_use_context_t* tool_use_context,
    ccode_tool_t* tool,
    const char* tool_use_id,
    const char* message_id,
    void* processed_input,
    const char* error,
    bool is_interrupt,
    const char* request_id,
    ccode_mcp_server_type_t mcp_server_type,
    const char* mcp_server_base_url,
    size_t* result_count
);

ccode_hook_result_t** ccode_run_pre_tool_use_hooks(
    ccode_tool_use_context_t* tool_use_context,
    ccode_tool_t* tool,
    void* processed_input,
    const char* tool_use_id,
    const char* message_id,
    const char* request_id,
    ccode_mcp_server_type_t mcp_server_type,
    const char* mcp_server_base_url,
    size_t* result_count
);

void ccode_free_hook_results(ccode_hook_result_t** results, size_t result_count);

#endif
