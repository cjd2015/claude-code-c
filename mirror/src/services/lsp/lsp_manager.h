#ifndef CCODE_LSP_MANAGER_H
#define CCODE_LSP_MANAGER_H

#include "lsp_client.h"
#include <stdbool.h>
#include <stdlib.h>

#define LSP_MAX_SERVERS 8

typedef struct lsp_server_manager lsp_server_manager_t;

lsp_server_manager_t *lsp_manager_create(void);
void lsp_manager_destroy(lsp_server_manager_t *manager);

int lsp_manager_initialize(lsp_server_manager_t *manager);
int lsp_manager_shutdown(lsp_server_manager_t *manager);

lsp_client_t *lsp_manager_get_server(lsp_server_manager_t *manager, const char *file_path);
lsp_client_t *lsp_manager_ensure_server(lsp_server_manager_t *manager, const char *file_path);

int lsp_manager_send_request(lsp_server_manager_t *manager, const char *file_path, const char *method, const char *params_json, char *response, size_t response_size);
int lsp_manager_send_notification(lsp_server_manager_t *manager, const char *file_path, const char *method, const char *params_json);

int lsp_manager_open_file(lsp_server_manager_t *manager, const char *file_path, const char *content, const char *language_id);
int lsp_manager_change_file(lsp_server_manager_t *manager, const char *file_path, const char *content);
int lsp_manager_save_file(lsp_server_manager_t *manager, const char *file_path);
int lsp_manager_close_file(lsp_server_manager_t *manager, const char *file_path);

int lsp_manager_completion(lsp_server_manager_t *manager, const char *file_path, int line, int character, lsp_completion_list_t *result);
int lsp_manager_definition(lsp_server_manager_t *manager, const char *file_path, int line, int character, lsp_definition_result_t *result);
int lsp_manager_diagnostics(lsp_server_manager_t *manager, lsp_diagnostic_file_t *files, int *file_count);

bool lsp_manager_is_file_open(lsp_server_manager_t *manager, const char *file_path);

#endif