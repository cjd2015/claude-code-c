#include "services/tools/tool_service.h"

#include "ccode/utils/stddefs.h"

#include "bootstrap/state.h"
#include "mcp.h"
#include "tools.h"
#include "utils/messages.h"

#define CCODE_TOOL_ORCHESTRATION_DEFAULT_CONCURRENCY 10

int ccode_tool_orchestration_get_max_concurrency(void) {
    const char* env_value = getenv("CLAUDE_CODE_MAX_TOOL_USE_CONCURRENCY");
    if (env_value != NULL) {
        int value = atoi(env_value);
        if (value > 0) {
            return value;
        }
    }
    return CCODE_TOOL_ORCHESTRATION_DEFAULT_CONCURRENCY;
}

static bool ccode_tool_is_concurrency_safe(
    ccode_tool_t* tool,
    void* parsed_input,
    ccode_tool_use_context_t* context
) {
    if (tool == NULL || tool->is_concurrency_safe == NULL) {
        return false;
    }
    return tool->is_concurrency_safe(parsed_input, context);
}

ccode_batch_t* ccode_partition_tool_calls(
    ccode_tool_use_block_t* tool_use_messages,
    size_t tool_use_count,
    ccode_tool_use_context_t* tool_use_context,
    ccode_tool_t** available_tools,
    size_t tool_count
) {
    if (tool_use_messages == NULL || tool_use_count == 0) {
        return NULL;
    }

    ccode_batch_t* batches = (ccode_batch_t*)calloc(16, sizeof(ccode_batch_t));
    if (batches == NULL) {
        return NULL;
    }
    size_t batch_capacity = 16;
    size_t batch_count = 0;

    for (size_t i = 0; i < tool_use_count; i++) {
        ccode_tool_use_block_t* tool_use = &tool_use_messages[i];

        ccode_tool_t* tool = ccode_find_tool_by_name_array(
            available_tools,
            tool_count,
            tool_use->name
        );

        bool is_concurrency_safe = false;
        if (tool != NULL && tool_use->input != NULL) {
            is_concurrency_safe = ccode_tool_is_concurrency_safe(
                tool,
                tool_use->input,
                tool_use_context
            );
        }

        if (is_concurrency_safe && batch_count > 0 && batches[batch_count - 1].is_concurrency_safe) {
            ccode_batch_t* batch = &batches[batch_count - 1];
            ccode_tool_use_block_t* new_blocks = (ccode_tool_use_block_t*)realloc(
                batch->blocks,
                (batch->block_count + 1) * sizeof(ccode_tool_use_block_t)
            );
            if (new_blocks == NULL) {
                ccode_free_batches(batches, batch_count);
                return NULL;
            }
            batch->blocks = new_blocks;
            batch->blocks[batch->block_count] = *tool_use;
            batch->block_count++;
        } else {
            if (batch_count >= batch_capacity) {
                ccode_batch_t* new_batches = (ccode_batch_t*)realloc(
                    batches,
                    batch_capacity * 2 * sizeof(ccode_batch_t)
                );
                if (new_batches == NULL) {
                    ccode_free_batches(batches, batch_count);
                    return NULL;
                }
                batches = new_batches;
                batch_capacity *= 2;
            }

            ccode_tool_use_block_t* blocks = (ccode_tool_use_block_t*)malloc(
                sizeof(ccode_tool_use_block_t)
            );
            if (blocks == NULL) {
                ccode_free_batches(batches, batch_count);
                return NULL;
            }
            blocks[0] = *tool_use;

            batches[batch_count].is_concurrency_safe = is_concurrency_safe;
            batches[batch_count].blocks = blocks;
            batches[batch_count].block_count = 1;
            batch_count++;
        }
    }

    if (batch_count == 0) {
        free(batches);
        return NULL;
    }

    return batches;
}

void ccode_free_batches(ccode_batch_t* batches, size_t batch_count) {
    if (batches == NULL) {
        return;
    }

    for (size_t i = 0; i < batch_count; i++) {
        free(batches[i].blocks);
    }
    free(batches);
}

void ccode_message_update_lazy_init(ccode_message_update_lazy_t* update) {
    if (update == NULL) {
        return;
    }
    update->magic = CCODE_MESSAGE_UPDATE_LAZY_MAGIC;
    update->message = NULL;
    update->context_modifier = NULL;
}

void ccode_message_update_lazy_dispose(ccode_message_update_lazy_t* update) {
    if (update == NULL) {
        return;
    }
    if (update->magic != CCODE_MESSAGE_UPDATE_LAZY_MAGIC &&
        update->magic != CCODE_MESSAGE_UPDATE_LAZY_MAGIC_INVERSE) {
        return;
    }

    if (update->message != NULL) {
        ccode_message_destroy(update->message);
    }

    if (update->context_modifier != NULL) {
        free(update->context_modifier->tool_use_id);
        free(update->context_modifier);
    }

    update->magic = 0;
}

ccode_streaming_tool_executor_t* ccode_streaming_tool_executor_create(
    ccode_tool_t** tool_definitions,
    size_t tool_count,
    void* can_use_tool_callback,
    ccode_tool_use_context_t* tool_use_context
) {
    ccode_streaming_tool_executor_t* executor = (ccode_streaming_tool_executor_t*)calloc(
        1,
        sizeof(ccode_streaming_tool_executor_t)
    );
    if (executor == NULL) {
        return NULL;
    }

    executor->tool_capacity = 16;
    executor->tools = (ccode_tracked_tool_t*)calloc(
        executor->tool_capacity,
        sizeof(ccode_tracked_tool_t)
    );
    if (executor->tools == NULL) {
        free(executor);
        return NULL;
    }

    executor->tool_use_context = tool_use_context;
    (void)tool_definitions;
    (void)tool_count;
    (void)can_use_tool_callback;

    return executor;
}

void ccode_streaming_tool_executor_destroy(ccode_streaming_tool_executor_t* executor) {
    if (executor == NULL) {
        return;
    }

    if (executor->tools != NULL) {
        for (size_t i = 0; i < executor->tool_count; i++) {
            ccode_tracked_tool_t* tool = &executor->tools[i];
            free(tool->id);
            free(tool->block);
            for (size_t j = 0; j < tool->result_count; j++) {
                ccode_message_destroy(tool->results[j]);
            }
            free(tool->results);
            for (size_t j = 0; j < tool->pending_progress_count; j++) {
                ccode_message_destroy(tool->pending_progress[j]);
            }
            free(tool->pending_progress);
        }
        free(executor->tools);
    }

    free(executor);
}

void ccode_streaming_tool_executor_add_tool(
    ccode_streaming_tool_executor_t* executor,
    ccode_tool_use_block_t* block,
    ccode_assistant_message_t* assistant_message
) {
    if (executor == NULL || block == NULL) {
        return;
    }

    if (executor->tool_count >= executor->tool_capacity) {
        ccode_tracked_tool_t* new_tools = (ccode_tracked_tool_t*)realloc(
            executor->tools,
            executor->tool_capacity * 2 * sizeof(ccode_tracked_tool_t)
        );
        if (new_tools == NULL) {
            return;
        }
        executor->tools = new_tools;
        executor->tool_capacity *= 2;
    }

    ccode_tracked_tool_t* tool = &executor->tools[executor->tool_count];

    tool->id = strdup(block->id ? block->id : "");
    tool->block = (ccode_tool_use_block_t*)malloc(sizeof(ccode_tool_use_block_t));
    if (tool->block != NULL) {
        tool->block->id = strdup(block->id ? block->id : "");
        tool->block->name = strdup(block->name ? block->name : "");
        tool->block->input = NULL;
    }
    tool->assistant_message = assistant_message;
    tool->status = CCODE_TOOL_STATUS_QUEUED;
    tool->is_concurrency_safe = true;
    tool->results = NULL;
    tool->result_count = 0;
    tool->pending_progress = NULL;
    tool->pending_progress_count = 0;
    tool->context_modifiers = NULL;
    tool->context_modifier_count = 0;

    executor->tool_count++;
}

void ccode_streaming_tool_executor_discard(ccode_streaming_tool_executor_t* executor) {
    if (executor == NULL) {
        return;
    }
    executor->discarded = true;
}

ccode_message_update_lazy_t** ccode_streaming_tool_executor_get_completed_results(
    ccode_streaming_tool_executor_t* executor,
    size_t* result_count
) {
    if (executor == NULL || result_count == NULL) {
        return NULL;
    }

    *result_count = 0;
    if (executor->discarded) {
        return NULL;
    }

    ccode_message_update_lazy_t** results = NULL;
    size_t capacity = 16;
    size_t count = 0;

    results = (ccode_message_update_lazy_t**)calloc(capacity, sizeof(ccode_message_update_lazy_t*));
    if (results == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < executor->tool_count; i++) {
        ccode_tracked_tool_t* tool = &executor->tools[i];

        while (tool->pending_progress_count > 0 && count < capacity) {
            ccode_message_update_lazy_t* update = (ccode_message_update_lazy_t*)malloc(
                sizeof(ccode_message_update_lazy_t)
            );
            if (update != NULL) {
                ccode_message_update_lazy_init(update);
                update->message = tool->pending_progress[0];

                results[count++] = update;
            }

            for (size_t j = 0; j < tool->pending_progress_count - 1; j++) {
                tool->pending_progress[j] = tool->pending_progress[j + 1];
            }
            tool->pending_progress_count--;
        }

        if (tool->status == CCODE_TOOL_STATUS_COMPLETED && tool->results != NULL) {
            tool->status = CCODE_TOOL_STATUS_YIELDED;

            for (size_t j = 0; j < tool->result_count; j++) {
                if (count >= capacity) {
                    ccode_message_update_lazy_t** new_results = (ccode_message_update_lazy_t**)realloc(
                        results,
                        capacity * 2 * sizeof(ccode_message_update_lazy_t*)
                    );
                    if (new_results == NULL) {
                        *result_count = count;
                        return results;
                    }
                    results = new_results;
                    capacity *= 2;
                }

                ccode_message_update_lazy_t* update = (ccode_message_update_lazy_t*)malloc(
                    sizeof(ccode_message_update_lazy_t)
                );
                if (update != NULL) {
                    ccode_message_update_lazy_init(update);
                    update->message = tool->results[j];
                    results[count++] = update;
                }
            }
        } else if (tool->status == CCODE_TOOL_STATUS_EXECUTING && !tool->is_concurrency_safe) {
            break;
        }
    }

    *result_count = count;
    return results;
}

ccode_message_update_lazy_t** ccode_streaming_tool_executor_get_remaining_results(
    ccode_streaming_tool_executor_t* executor,
    size_t* result_count
) {
    if (executor == NULL || result_count == NULL) {
        return NULL;
    }

    *result_count = 0;
    if (executor->discarded) {
        return NULL;
    }

    return ccode_streaming_tool_executor_get_completed_results(executor, result_count);
}

ccode_tool_use_context_t* ccode_streaming_tool_executor_get_updated_context(
    ccode_streaming_tool_executor_t* executor
) {
    if (executor == NULL) {
        return NULL;
    }
    return executor->tool_use_context;
}

ccode_tool_execution_result_t* ccode_tool_execution_result_create(void) {
    ccode_tool_execution_result_t* result = (ccode_tool_execution_result_t*)calloc(
        1,
        sizeof(ccode_tool_execution_result_t)
    );
    return result;
}

void ccode_tool_execution_result_destroy(ccode_tool_execution_result_t* result) {
    if (result == NULL) {
        return;
    }
    free(result->output);
    free(result);
}

char* ccode_classify_tool_error(void* error) {
    (void)error;
    return strdup("Error");
}

char* ccode_rule_source_to_otel_source(
    const char* rule_source,
    ccode_permission_behavior_t behavior
) {
    if (rule_source == NULL) {
        return strdup("config");
    }

    if (strcmp(rule_source, "session") == 0) {
        return strdup(behavior == CCODE_PERMISSION_BEHAVIOR_ALLOW ? "user_temporary" : "user_reject");
    } else if (strcmp(rule_source, "localSettings") == 0 ||
               strcmp(rule_source, "userSettings") == 0) {
        return strdup(behavior == CCODE_PERMISSION_BEHAVIOR_ALLOW ? "user_permanent" : "user_reject");
    }

    return strdup("config");
}

char* ccode_decision_reason_to_otel_source(
    void* reason,
    ccode_permission_behavior_t behavior
) {
    (void)reason;
    if (behavior == CCODE_PERMISSION_BEHAVIOR_ALLOW) {
        return strdup("user_temporary");
    } else if (behavior == CCODE_PERMISSION_BEHAVIOR_DENY) {
        return strdup("user_reject");
    }
    return strdup("config");
}

ccode_permission_result_t* ccode_resolve_hook_permission_decision(
    ccode_permission_result_t* hook_permission_result,
    ccode_tool_t* tool,
    void* input,
    ccode_tool_use_context_t* tool_use_context,
    void* can_use_tool_callback,
    ccode_assistant_message_t* assistant_message,
    const char* tool_use_id
) {
    (void)tool;
    (void)input;
    (void)tool_use_context;
    (void)can_use_tool_callback;
    (void)assistant_message;
    (void)tool_use_id;

    ccode_permission_result_t* result = (ccode_permission_result_t*)calloc(
        1,
        sizeof(ccode_permission_result_t)
    );
    if (result == NULL) {
        return NULL;
    }

    if (hook_permission_result != NULL &&
        hook_permission_result->behavior == CCODE_PERMISSION_BEHAVIOR_ALLOW) {
        result->behavior = CCODE_PERMISSION_BEHAVIOR_ALLOW;
        result->message = hook_permission_result->message ? strdup(hook_permission_result->message) : NULL;
        result->updated_input = hook_permission_result->updated_input ? strdup(hook_permission_result->updated_input) : NULL;
    } else if (hook_permission_result != NULL &&
               hook_permission_result->behavior == CCODE_PERMISSION_BEHAVIOR_DENY) {
        result->behavior = CCODE_PERMISSION_BEHAVIOR_DENY;
        result->message = hook_permission_result->message ? strdup(hook_permission_result->message) : strdup("Denied by hook");
    } else {
        result->behavior = CCODE_PERMISSION_BEHAVIOR_ASK;
    }

    return result;
}

ccode_mcp_server_type_t ccode_get_mcp_server_type(
    const char* tool_name,
    void** mcp_clients,
    size_t client_count
) {
    if (tool_name == NULL || mcp_clients == NULL || client_count == 0) {
        return CCODE_MCP_SERVER_TYPE_UNKNOWN;
    }

    if (strncmp(tool_name, "mcp__", 5) != 0) {
        return CCODE_MCP_SERVER_TYPE_UNKNOWN;
    }

    return CCODE_MCP_SERVER_TYPE_STDIO;
}

char* ccode_get_mcp_server_base_url(
    const char* tool_name,
    void** mcp_clients,
    size_t client_count
) {
    (void)tool_name;
    (void)mcp_clients;
    (void)client_count;
    return NULL;
}

void ccode_message_destroy(ccode_message_t* message) {
    if (message == NULL) {
        return;
    }
    free(message->content);
    free(message->uuid);
    free(message);
}

ccode_tool_t* ccode_find_tool_by_name_array(
    ccode_tool_t** tools,
    size_t tool_count,
    const char* name
) {
    if (tools == NULL || name == NULL || *name == '\0') {
        return NULL;
    }

    for (size_t i = 0; i < tool_count; i++) {
        if (tools[i] != NULL && tools[i]->name != NULL) {
            if (strcmp(tools[i]->name, name) == 0) {
                return tools[i];
            }
        }
    }

    return NULL;
}
