#ifndef CCODE_LSP_JSONRPC_H
#define CCODE_LSP_JSONRPC_H

#include "lsp_types.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef enum {
  JSONRPC_PARSE_ERROR = -32700,
  JSONRPC_INVALID_REQUEST = -32600,
  JSONRPC_METHOD_NOT_FOUND = -32601,
  JSONRPC_INVALID_PARAMS = -32602,
  JSONRPC_INTERNAL_ERROR = -32603,
  JSONRPC_SERVER_ERROR = -32000,
  JSONRPC_CONTENT_MODIFIED = -32801
} jsonrpc_error_code_t;

typedef enum {
  JSONRPC_MESSAGE_TYPE_REQUEST,
  JSONRPC_MESSAGE_TYPE_RESPONSE,
  JSONRPC_MESSAGE_TYPE_NOTIFICATION
} jsonrpc_message_type_t;

typedef struct jsonrpc_message jsonrpc_message_t;

typedef void (*jsonrpc_response_callback_t)(const char *id, void *result, void *user_data);
typedef void (*jsonrpc_error_callback_t)(const char *id, int code, const char *message, void *user_data);
typedef void (*jsonrpc_notification_handler_t)(const char *method, void *params, void *user_data);

struct jsonrpc_message {
    char *jsonrpc;
    char *id;
    char *method;
    char *params_json;
    char *result_json;
    int error_code;
    char *error_message;
};

jsonrpc_message_t *jsonrpc_message_create(void);
void jsonrpc_message_destroy(jsonrpc_message_t *msg);

int jsonrpc_message_parse(jsonrpc_message_t *msg, const char *json, size_t json_len);

int jsonrpc_encode_request(char *buffer, size_t buffer_size, const char *id, const char *method, const char *params_json);
int jsonrpc_encode_notification(char *buffer, size_t buffer_size, const char *method, const char *params_json);
int jsonrpc_encode_response(char *buffer, size_t buffer_size, const char *id, const char *result_json);
int jsonrpc_encode_error_response(char *buffer, size_t buffer_size, const char *id, int code, const char *message);

jsonrpc_message_type_t jsonrpc_message_get_type(const jsonrpc_message_t *msg);
const char *jsonrpc_message_get_method(const jsonrpc_message_t *msg);
const char *jsonrpc_message_get_id(const jsonrpc_message_t *msg);
const char *jsonrpc_message_get_params(const jsonrpc_message_t *msg);
const char *jsonrpc_message_get_result(const jsonrpc_message_t *msg);
int jsonrpc_message_get_error_code(const jsonrpc_message_t *msg);
const char *jsonrpc_message_get_error_message(const jsonrpc_message_t *msg);

uint64_t jsonrpc_generate_id(void);

#endif