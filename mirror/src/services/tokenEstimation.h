#ifndef CCODE_TOKEN_ESTIMATION_H
#define CCODE_TOKEN_ESTIMATION_H

#include <stddef.h>

#define TOKEN_COUNT_THINKING_BUDGET 1024
#define TOKEN_COUNT_MAX_TOKENS 2048

typedef enum ccode_content_block_type {
    CCODE_BLOCK_TEXT,
    CCODE_BLOCK_IMAGE,
    CCODE_BLOCK_DOCUMENT,
    CCODE_BLOCK_TOOL_RESULT,
    CCODE_BLOCK_TOOL_USE,
    CCODE_BLOCK_THINKING,
    CCODE_BLOCK_REDACTED_THINKING,
    CCODE_BLOCK_UNKNOWN
} ccode_content_block_type_t;

typedef struct ccode_message {
    char* type;
    void* message;
    void* attachment;
} ccode_message_t;

typedef struct ccode_content_block {
    ccode_content_block_type_t type;
    char* text;
    void* input;
    char* name;
    void* data;
    void* content;
} ccode_content_block_t;

int ccode_rough_token_count_estimation(const char* content, double bytes_per_token);

double ccode_bytes_per_token_for_file_type(const char* file_extension);

int ccode_rough_token_count_estimation_for_file_type(const char* content, const char* file_extension);

int ccode_rough_token_count_estimation_for_messages(ccode_message_t* messages, size_t message_count);

int ccode_rough_token_count_estimation_for_message(ccode_message_t* message);

int ccode_rough_token_count_estimation_for_content(void* content);

int ccode_rough_token_count_estimation_for_block(ccode_content_block_t* block);

int ccode_has_thinking_blocks(void* messages, size_t message_count);

#endif