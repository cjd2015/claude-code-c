#include "services/tokenEstimation.h"

#include "ccode/utils/stddefs.h"

#define DEFAULT_BYTES_PER_TOKEN 4.0
#define JSON_BYTES_PER_TOKEN 2.0
#define IMAGE_TOKEN_ESTIMATE 2000

static int ccode_is_empty_string(const char* str) {
    return str == NULL || *str == '\0';
}

int ccode_rough_token_count_estimation(const char* content, double bytes_per_token) {
    if (ccode_is_empty_string(content)) {
        return 0;
    }
    return (int)round(strlen(content) / bytes_per_token);
}

double ccode_bytes_per_token_for_file_type(const char* file_extension) {
    if (file_extension == NULL) {
        return DEFAULT_BYTES_PER_TOKEN;
    }
    if (strcmp(file_extension, "json") == 0 ||
        strcmp(file_extension, "jsonl") == 0 ||
        strcmp(file_extension, "jsonc") == 0) {
        return JSON_BYTES_PER_TOKEN;
    }
    return DEFAULT_BYTES_PER_TOKEN;
}

int ccode_rough_token_count_estimation_for_file_type(const char* content, const char* file_extension) {
    double bytes_per_token = ccode_bytes_per_token_for_file_type(file_extension);
    return ccode_rough_token_count_estimation(content, bytes_per_token);
}

int ccode_has_thinking_blocks(void* messages, size_t message_count) {
    ccode_message_t* msgs = (ccode_message_t*)messages;
    if (msgs == NULL) {
        return 0;
    }
    for (size_t i = 0; i < message_count; i++) {
        ccode_message_t* msg = &msgs[i];
        if (msg == NULL) {
            continue;
        }
        if (msg->type == NULL || strcmp(msg->type, "assistant") != 0) {
            continue;
        }
    }
    return 0;
}

int ccode_rough_token_count_estimation_for_messages(ccode_message_t* messages, size_t message_count) {
    if (messages == NULL || message_count == 0) {
        return 0;
    }
    int total_tokens = 0;
    for (size_t i = 0; i < message_count; i++) {
        total_tokens += ccode_rough_token_count_estimation_for_message(&messages[i]);
    }
    return total_tokens;
}

int ccode_rough_token_count_estimation_for_message(ccode_message_t* message) {
    if (message == NULL) {
        return 0;
    }
    if ((strcmp(message->type, "assistant") == 0 || strcmp(message->type, "user") == 0) &&
        message->message != NULL) {
        return ccode_rough_token_count_estimation_for_content(message->message);
    }
    if (strcmp(message->type, "attachment") == 0 && message->attachment != NULL) {
        return 0;
    }
    return 0;
}

int ccode_rough_token_count_estimation_for_content(void* content) {
    if (content == NULL) {
        return 0;
    }
    if (ccode_is_empty_string((const char*)content)) {
        return 0;
    }
    return ccode_rough_token_count_estimation((const char*)content, DEFAULT_BYTES_PER_TOKEN);
}

int ccode_rough_token_count_estimation_for_block(ccode_content_block_t* block) {
    if (block == NULL) {
        return 0;
    }
    switch (block->type) {
        case CCODE_BLOCK_TEXT:
            return ccode_rough_token_count_estimation(block->text, DEFAULT_BYTES_PER_TOKEN);
        case CCODE_BLOCK_IMAGE:
        case CCODE_BLOCK_DOCUMENT:
            return IMAGE_TOKEN_ESTIMATE;
        case CCODE_BLOCK_TOOL_RESULT:
            return ccode_rough_token_count_estimation_for_content(block->content);
        case CCODE_BLOCK_TOOL_USE: {
            int name_tokens = 0;
            if (block->name != NULL) {
                name_tokens = ccode_rough_token_count_estimation(block->name, DEFAULT_BYTES_PER_TOKEN);
            }
            return name_tokens;
        }
        case CCODE_BLOCK_THINKING:
            return ccode_rough_token_count_estimation(block->text, DEFAULT_BYTES_PER_TOKEN);
        case CCODE_BLOCK_REDACTED_THINKING:
            return ccode_rough_token_count_estimation((const char*)block->data, DEFAULT_BYTES_PER_TOKEN);
        case CCODE_BLOCK_UNKNOWN:
        default:
            return 0;
    }
}