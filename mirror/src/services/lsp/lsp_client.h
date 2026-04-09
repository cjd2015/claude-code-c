#ifndef CCODE_LSP_CLIENT_H
#define CCODE_LSP_CLIENT_H

#include "lsp_types.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct lsp_client lsp_client_t;

typedef void (*lsp_client_log_fn)(const char *message, void *user_data);
typedef void (*lsp_client_notification_fn)(const char *method, const char *params_json, void *user_data);

lsp_client_t *lsp_client_create(const char *server_name);
void lsp_client_destroy(lsp_client_t *client);

void lsp_client_set_log_callback(lsp_client_t *client, lsp_client_log_fn log_fn, void *user_data);
void lsp_client_set_notification_callback(lsp_client_t *client, lsp_client_notification_fn notify_fn, void *user_data);

int lsp_client_start(lsp_client_t *client, const char *command, char **args, int arg_count, const char *cwd);
int lsp_client_initialize(lsp_client_t *client, const char *workspace_root);
int lsp_client_stop(lsp_client_t *client);

bool lsp_client_is_initialized(const lsp_client_t *client);
lsp_server_state_t lsp_client_get_state(const lsp_client_t *client);

int lsp_client_send_request(lsp_client_t *client, const char *method, const char *params_json, char *response_buffer, size_t response_size);
int lsp_client_send_notification(lsp_client_t *client, const char *method, const char *params_json);

int lsp_client_text_document_did_open(lsp_client_t *client, const char *file_path, const char *content, const char *language_id);
int lsp_client_text_document_did_change(lsp_client_t *client, const char *file_path, const char *content);
int lsp_client_text_document_did_save(lsp_client_t *client, const char *file_path);
int lsp_client_text_document_did_close(lsp_client_t *client, const char *file_path);

int lsp_client_text_document_completion(lsp_client_t *client, const char *file_path, int line, int character, lsp_completion_list_t *result);
int lsp_client_text_document_definition(lsp_client_t *client, const char *file_path, int line, int character, lsp_definition_result_t *result);
int lsp_client_text_document_diagnostics(lsp_client_t *client, lsp_diagnostic_file_t *files, int *file_count);

const char *lsp_client_get_capabilities(lsp_client_t *client);
const char *lsp_client_get_last_error(lsp_client_t *client);

#endif