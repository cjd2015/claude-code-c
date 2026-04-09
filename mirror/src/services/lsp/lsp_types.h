#ifndef CCODE_LSP_TYPES_H
#define CCODE_LSP_TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define LSP_MAX_URI_LEN 512
#define LSP_MAX_METHOD_LEN 64
#define LSP_MAX_MESSAGE_LEN 65536

typedef enum {
  LSP_DIAGNOSTIC_ERROR = 1,
  LSP_DIAGNOSTIC_WARNING = 2,
  LSP_DIAGNOSTIC_INFO = 3,
  LSP_DIAGNOSTIC_HINT = 4
} lsp_diagnostic_severity_t;

typedef enum {
  LSP_SERVER_STATE_STOPPED = 0,
  LSP_SERVER_STATE_STARTING,
  LSP_SERVER_STATE_RUNNING,
  LSP_SERVER_STATE_STOPPING,
  LSP_SERVER_STATE_ERROR
} lsp_server_state_t;

typedef struct {
  int line;
  int character;
} lsp_position_t;

typedef struct {
  lsp_position_t start;
  lsp_position_t end;
} lsp_range_t;

typedef struct {
  char message[512];
  lsp_diagnostic_severity_t severity;
  lsp_range_t range;
  char source[64];
  char code[32];
} lsp_diagnostic_t;

typedef struct {
  char uri[LSP_MAX_URI_LEN];
  lsp_diagnostic_t diagnostics[10];
  int diagnostic_count;
} lsp_diagnostic_file_t;

typedef struct {
  char uri[LSP_MAX_URI_LEN];
  char language_id[64];
  int version;
  char text[65536];
} lsp_text_document_item_t;

typedef struct {
  char label[128];
  int kind;
  char detail[256];
  char documentation[512];
} lsp_completion_item_t;

typedef struct {
  lsp_completion_item_t items[50];
  int item_count;
  bool is_incomplete;
} lsp_completion_list_t;

typedef struct {
  char uri[LSP_MAX_URI_LEN];
  lsp_position_t line;
} lsp_text_document_position_params_t;

typedef struct {
  lsp_text_document_position_params_t text_document;
  lsp_position_t position;
} lsp_definition_params_t;

typedef struct {
  char uri[LSP_MAX_URI_LEN];
  lsp_range_t range;
  char name[256];
} lsp_location_t;

typedef struct {
  lsp_location_t locations[10];
  int location_count;
} lsp_definition_result_t;

typedef struct {
  int process_id;
  char root_path[512];
  char root_uri[LSP_MAX_URI_LEN];
  char initialization_options[2048];
  bool supports_workspace_folders;
} lsp_initialize_params_t;

typedef struct {
  bool dynamic_registration;
  bool will_save;
  bool will_save_wait_until;
  bool did_save;
} lsp_text_document_sync_t;

typedef struct {
  bool dynamic_registration;
  char content_formats[2][16];
} lsp_hover_capability_t;

typedef struct {
  bool dynamic_registration;
  bool link_support;
} lsp_definition_capability_t;

typedef struct {
  bool publish_diagnostics;
  bool related_information;
  bool tag_support;
  bool version_support;
} lsp_publish_diagnostics_capability_t;

typedef struct {
  bool dynamic_registration;
  lsp_text_document_sync_t synchronization;
  lsp_publish_diagnostics_capability_t publish_diagnostics;
  lsp_hover_capability_t hover;
  lsp_definition_capability_t definition;
} lsp_text_document_client_capabilities_t;

typedef struct {
  bool configuration;
  bool workspace_folders;
} lsp_workspace_client_capabilities_t;

typedef struct {
  lsp_workspace_client_capabilities_t workspace;
  lsp_text_document_client_capabilities_t text_document;
  char position_encodings[2][16];
} lsp_client_capabilities_t;

typedef struct {
  bool hover_provider;
  bool definition_provider;
  bool references_provider;
  bool completion_provider;
} lsp_server_capabilities_t;

typedef struct {
  lsp_server_capabilities_t capabilities;
  char server_info[256];
} lsp_initialize_result_t;

typedef struct {
  char command[256];
  char *args[32];
  int arg_count;
  char workspace_folder[512];
  char extension_to_language[256];
  int startup_timeout;
  int max_restarts;
} lsp_server_config_t;

typedef void (*lsp_notification_handler_t)(const char *method, void *params, void *user_data);

#endif