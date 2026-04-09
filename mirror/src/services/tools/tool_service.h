#ifndef CCODE_TOOL_SERVICE_H
#define CCODE_TOOL_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define CCODE_TOOL_ORCHESTRATION_MAX_CONCURRENCY 10
#define CCODE_TOOL_ORCHESTRATION_DEFAULT_CONCURRENCY 10

#define CCODE_MESSAGE_UPDATE_LAZY_MAGIC 0x434F544FUL
#define CCODE_MESSAGE_UPDATE_LAZY_MAGIC_INVERSE 0xF0BAC3C0UL

typedef enum ccode_tool_status {
    CCODE_TOOL_STATUS_QUEUED = 0,
    CCODE_TOOL_STATUS_EXECUTING,
    CCODE_TOOL_STATUS_COMPLETED,
    CCODE_TOOL_STATUS_YIELDED
} ccode_tool_status_t;

typedef enum ccode_mcp_server_type {
    CCODE_MCP_SERVER_TYPE_STDIO = 0,
    CCODE_MCP_SERVER_TYPE_SSE,
    CCODE_MCP_SERVER_TYPE_HTTP,
    CCODE_MCP_SERVER_TYPE_WS,
    CCODE_MCP_SERVER_TYPE_SDK,
    CCODE_MCP_SERVER_TYPE_SSE_IDE,
    CCODE_MCP_SERVER_TYPE_WS_IDE,
    CCODE_MCP_SERVER_TYPE_CLAUDEAI_PROXY,
    CCODE_MCP_SERVER_TYPE_UNKNOWN
} ccode_mcp_server_type_t;

typedef enum ccode_permission_behavior {
    CCODE_PERMISSION_BEHAVIOR_ALLOW = 0,
    CCODE_PERMISSION_BEHAVIOR_DENY,
    CCODE_PERMISSION_BEHAVIOR_ASK,
    CCODE_PERMISSION_BEHAVIOR_UNKNOWN
} ccode_permission_behavior_t;

typedef struct ccode_tool_use_block {
    char* id;
    char* name;
    void* input;
} ccode_tool_use_block_t;

typedef struct ccode_message {
    char type;
    void* content;
    char* uuid;
} ccode_message_t;

typedef struct ccode_tool_use_context {
    void* messages;
    void* options;
    void* abort_controller;
    void* app_state;
    void (*set_in_progress_tool_use_ids)(void* ids);
    void* (*get_app_state)(void);
} ccode_tool_use_context_t;

typedef struct ccode_assistant_message {
    char* id;
    char* request_id;
    ccode_message_t message;
    char* uuid;
} ccode_assistant_message_t;

typedef struct ccode_tool {
    const char* name;
    void* input_schema;
    void* (*call)(void* input, void* context, void* can_use_tool, void* assistant_message, void* progress_callback);
    bool (*is_concurrency_safe)(void* input, void* context);
    bool (*validate_input)(void* input, void* context);
    void* (*map_tool_result_to_tool_result_block_param)(void* result, const char* tool_use_id);
    int max_result_size_chars;
    bool is_mcp;
    char** aliases;
    size_t alias_count;
} ccode_tool_t;

typedef struct ccode_tool_result {
    int success;
    int exit_code;
    char* output;
} ccode_tool_result_t;

typedef struct ccode_context_modifier {
    char* tool_use_id;
    ccode_tool_use_context_t* (*modify_context)(ccode_tool_use_context_t* context);
} ccode_context_modifier_t;

typedef struct ccode_message_update_lazy {
    uint32_t magic;
    ccode_message_t* message;
    ccode_context_modifier_t* context_modifier;
} ccode_message_update_lazy_t;

typedef struct ccode_batch {
    bool is_concurrency_safe;
    ccode_tool_use_block_t* blocks;
    size_t block_count;
} ccode_batch_t;

typedef struct ccode_tracked_tool {
    char* id;
    ccode_tool_use_block_t* block;
    ccode_assistant_message_t* assistant_message;
    ccode_tool_status_t status;
    bool is_concurrency_safe;
    void* promise;
    ccode_message_t** results;
    size_t result_count;
    ccode_message_t** pending_progress;
    size_t pending_progress_count;
    ccode_context_modifier_t** context_modifiers;
    size_t context_modifier_count;
} ccode_tracked_tool_t;

typedef struct ccode_streaming_tool_executor {
    ccode_tracked_tool_t* tools;
    size_t tool_count;
    size_t tool_capacity;
    ccode_tool_use_context_t* tool_use_context;
    bool has_errored;
    char errored_tool_description[256];
    void* sibling_abort_controller;
    bool discarded;
    void (*progress_available_callback)(void);
} ccode_streaming_tool_executor_t;

typedef struct ccode_tool_execution_result {
    bool success;
    char* output;
    int exit_code;
    void* structured_output;
    ccode_context_modifier_t* context_modifier;
    void* mcp_meta;
} ccode_tool_execution_result_t;

typedef struct ccode_permission_result {
    ccode_permission_behavior_t behavior;
    char* message;
    char* updated_input;
    void* decision_reason;
    bool user_modified;
} ccode_permission_result_t;

typedef struct ccode_hook_result {
    ccode_message_t* message;
    char* blocking_error;
    bool prevent_continuation;
    char* stop_reason;
    char** additional_contexts;
    size_t additional_context_count;
} ccode_hook_result_t;

int ccode_tool_orchestration_get_max_concurrency(void);

ccode_batch_t* ccode_partition_tool_calls(
    ccode_tool_use_block_t* tool_use_messages,
    size_t tool_use_count,
    ccode_tool_use_context_t* tool_use_context,
    ccode_tool_t** available_tools,
    size_t tool_count
);

void ccode_free_batches(ccode_batch_t* batches, size_t batch_count);

void ccode_message_update_lazy_init(ccode_message_update_lazy_t* update);
void ccode_message_update_lazy_dispose(ccode_message_update_lazy_t* update);

ccode_streaming_tool_executor_t* ccode_streaming_tool_executor_create(
    ccode_tool_t** tool_definitions,
    size_t tool_count,
    void* can_use_tool_callback,
    ccode_tool_use_context_t* tool_use_context
);

void ccode_streaming_tool_executor_destroy(ccode_streaming_tool_executor_t* executor);

void ccode_streaming_tool_executor_add_tool(
    ccode_streaming_tool_executor_t* executor,
    ccode_tool_use_block_t* block,
    ccode_assistant_message_t* assistant_message
);

void ccode_streaming_tool_executor_discard(ccode_streaming_tool_executor_t* executor);

ccode_message_update_lazy_t** ccode_streaming_tool_executor_get_completed_results(
    ccode_streaming_tool_executor_t* executor,
    size_t* result_count
);

ccode_message_update_lazy_t** ccode_streaming_tool_executor_get_remaining_results(
    ccode_streaming_tool_executor_t* executor,
    size_t* result_count
);

ccode_tool_use_context_t* ccode_streaming_tool_executor_get_updated_context(
    ccode_streaming_tool_executor_t* executor
);

ccode_tool_execution_result_t* ccode_tool_execution_result_create(void);
void ccode_tool_execution_result_destroy(ccode_tool_execution_result_t* result);

char* ccode_classify_tool_error(void* error);

char* ccode_rule_source_to_otel_source(const char* rule_source, ccode_permission_behavior_t behavior);
char* ccode_decision_reason_to_otel_source(void* reason, ccode_permission_behavior_t behavior);

ccode_permission_result_t* ccode_resolve_hook_permission_decision(
    ccode_permission_result_t* hook_permission_result,
    ccode_tool_t* tool,
    void* input,
    ccode_tool_use_context_t* tool_use_context,
    void* can_use_tool_callback,
    ccode_assistant_message_t* assistant_message,
    const char* tool_use_id
);

ccode_mcp_server_type_t ccode_get_mcp_server_type(
    const char* tool_name,
    void** mcp_clients,
    size_t client_count
);

char* ccode_get_mcp_server_base_url(
    const char* tool_name,
    void** mcp_clients,
    size_t client_count
);

void ccode_message_destroy(ccode_message_t* message);

ccode_tool_t* ccode_find_tool_by_name_array(
    ccode_tool_t** tools,
    size_t tool_count,
    const char* name
);

#endif
