#include "services/tools/tool_hooks.h"

#include "ccode/utils/stddefs.h"

#include "utils/log.h"

ccode_hook_result_t* ccode_hook_result_create(void) {
    ccode_hook_result_t* result = (ccode_hook_result_t*)calloc(1, sizeof(ccode_hook_result_t));
    return result;
}

void ccode_hook_result_destroy(ccode_hook_result_t* result) {
    if (result == NULL) {
        return;
    }

    if (result->message != NULL) {
        free(result->message);
    }
    if (result->blocking_error != NULL) {
        free(result->blocking_error);
    }
    if (result->stop_reason != NULL) {
        free(result->stop_reason);
    }
    if (result->additional_contexts != NULL) {
        for (size_t i = 0; i < result->additional_context_count; i++) {
            free(result->additional_contexts[i]);
        }
        free(result->additional_contexts);
    }

    free(result);
}

int ccode_execute_pre_tool_hooks(
    const char* tool_name,
    const char* tool_use_id,
    void* processed_input,
    ccode_tool_use_context_t* tool_use_context,
    const char* permission_mode,
    void* abort_signal,
    ccode_hook_result_t** results,
    size_t* result_count
) {
    (void)tool_name;
    (void)tool_use_id;
    (void)processed_input;
    (void)tool_use_context;
    (void)permission_mode;
    (void)abort_signal;
    (void)results;
    (void)result_count;

    return 0;
}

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
) {
    (void)tool_name;
    (void)tool_use_id;
    (void)tool_input;
    (void)tool_output;
    (void)tool_use_context;
    (void)permission_mode;
    (void)abort_signal;
    (void)results;
    (void)result_count;

    return 0;
}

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
) {
    (void)tool_name;
    (void)tool_use_id;
    (void)processed_input;
    (void)error;
    (void)tool_use_context;
    (void)is_interrupt;
    (void)permission_mode;
    (void)abort_signal;
    (void)results;
    (void)result_count;

    return 0;
}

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
) {
    (void)tool_use_context;
    (void)tool;
    (void)tool_use_id;
    (void)message_id;
    (void)tool_input;
    (void)tool_response;
    (void)request_id;
    (void)mcp_server_type;
    (void)mcp_server_base_url;

    if (result_count == NULL) {
        return NULL;
    }

    *result_count = 0;
    return NULL;
}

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
) {
    (void)tool_use_context;
    (void)tool;
    (void)tool_use_id;
    (void)message_id;
    (void)processed_input;
    (void)error;
    (void)is_interrupt;
    (void)request_id;
    (void)mcp_server_type;
    (void)mcp_server_base_url;

    if (result_count == NULL) {
        return NULL;
    }

    *result_count = 0;
    return NULL;
}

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
) {
    (void)tool_use_context;
    (void)tool;
    (void)processed_input;
    (void)tool_use_id;
    (void)message_id;
    (void)request_id;
    (void)mcp_server_type;
    (void)mcp_server_base_url;

    if (result_count == NULL) {
        return NULL;
    }

    *result_count = 0;
    return NULL;
}

void ccode_free_hook_results(ccode_hook_result_t** results, size_t result_count) {
    if (results == NULL) {
        return;
    }

    for (size_t i = 0; i < result_count; i++) {
        ccode_hook_result_destroy(results[i]);
    }
    free(results);
}
