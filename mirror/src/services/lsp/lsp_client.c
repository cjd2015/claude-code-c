#include "lsp_client.h"
#include "lsp_jsonrpc.h"
#include "ccode/utils/stddefs.h"

#define MAX_PENDING_HANDLERS 16

typedef struct {
    char method[64];
    lsp_client_notification_fn handler;
    void *user_data;
} pending_notification_handler_t;

struct lsp_client {
    char server_name[64];
    lsp_server_state_t state;
    
    HANDLE process_handle;
    HANDLE stdin_pipe;
    HANDLE stdout_pipe;
    
    lsp_client_log_fn log_fn;
    void *log_user_data;
    lsp_client_notification_fn notify_fn;
    void *notify_user_data;
    
    bool is_initialized;
    char capabilities_json[4096];
    char last_error[512];
    
    pending_notification_handler_t pending_notifications[MAX_PENDING_HANDLERS];
    int pending_count;
    
    CRITICAL_SECTION state_lock;
    HANDLE read_thread;
    HANDLE stop_event;
};

static void lsp_log(lsp_client_t *client, const char *level, const char *msg) {
    if (client->log_fn) {
        char full_msg[1024];
        snprintf(full_msg, sizeof(full_msg), "[LSP %s %s] %s", level, client->server_name, msg);
        client->log_fn(full_msg, client->log_user_data);
    }
}

static void lsp_log_debug(lsp_client_t *client, const char *msg) {
    lsp_log(client, "DEBUG", msg);
}

static void lsp_log_error(lsp_client_t *client, const char *msg) {
    lsp_log(client, "ERROR", msg);
    strncpy(client->last_error, msg, sizeof(client->last_error) - 1);
}

static char *path_to_file_uri(const char *path) {
    static char uri[512];
    int pos = 0;
    
    strcpy(uri, "file:///");
    pos = 8;
    
    for (int i = 0; path[i] && pos < sizeof(uri) - 1; i++) {
        if (path[i] == '\\') {
            uri[pos++] = '/';
        } else if (path[i] == ':') {
            uri[pos++] = path[i];
        } else {
            uri[pos++] = path[i];
        }
    }
    uri[pos] = '\0';
    
    return uri;
}

static DWORD WINAPI read_thread_func(LPVOID param) {
    lsp_client_t *client = (lsp_client_t *)param;
    char buffer[8192];
    DWORD bytes_read;
    char message_buffer[16384];
    int msg_pos = 0;
    
    SetEvent(client->stop_event);
    
    while (ReadFile(client->stdout_pipe, buffer, sizeof(buffer) - 1, &bytes_read, NULL)) {
        if (bytes_read == 0) break;
        
        buffer[bytes_read] = '\0';
        
        for (DWORD i = 0; i < bytes_read; i++) {
            message_buffer[msg_pos++] = buffer[i];
            
            if (msg_pos > 4 && 
                message_buffer[msg_pos - 4] == '\r' && 
                message_buffer[msg_pos - 3] == '\n' &&
                message_buffer[msg_pos - 2] == '\r' &&
                message_buffer[msg_pos - 1] == '\n') {
                
                message_buffer[msg_pos - 4] = '\0';
                
                if (msg_pos > 4) {
                    lsp_log_debug(client, message_buffer);
                    
                    jsonrpc_message_t *msg = jsonrpc_message_create();
                    if (jsonrpc_message_parse(msg, message_buffer, msg_pos - 4) == 0) {
                        jsonrpc_message_type_t msg_type = jsonrpc_message_get_type(msg);
                        
                        if (msg_type == JSONRPC_MESSAGE_TYPE_NOTIFICATION) {
                            const char *method = jsonrpc_message_get_method(msg);
                            const char *params = jsonrpc_message_get_params(msg);
                            
                            if (client->notify_fn && method) {
                                client->notify_fn(method, params ? params : "{}", client->notify_user_data);
                            }
                            
                            if (strcmp(method, "textDocument/publishDiagnostics") == 0) {
                                lsp_log_debug(client, "Received diagnostics notification");
                            }
                        } else if (msg_type == JSONRPC_MESSAGE_TYPE_RESPONSE) {
                            lsp_log_debug(client, "Received response");
                        }
                    }
                    jsonrpc_message_destroy(msg);
                }
                
                msg_pos = 0;
            }
        }
        
        if (msg_pos >= sizeof(message_buffer) - 1) {
            msg_pos = 0;
        }
    }
    
    return 0;
}

lsp_client_t *lsp_client_create(const char *server_name) {
    lsp_client_t *client = (lsp_client_t *)calloc(1, sizeof(lsp_client_t));
    if (!client) return NULL;
    
    strncpy(client->server_name, server_name, sizeof(client->server_name) - 1);
    client->state = LSP_SERVER_STATE_STOPPED;
    client->is_initialized = false;
    client->stop_event = CreateEvent(NULL, TRUE, FALSE, NULL);
    
    InitializeCriticalSection(&client->state_lock);
    
    return client;
}

void lsp_client_destroy(lsp_client_t *client) {
    if (!client) return;
    
    lsp_client_stop(client);
    DeleteCriticalSection(&client->state_lock);
    CloseHandle(client->stop_event);
    free(client);
}

void lsp_client_set_log_callback(lsp_client_t *client, lsp_client_log_fn log_fn, void *user_data) {
    client->log_fn = log_fn;
    client->log_user_data = user_data;
}

void lsp_client_set_notification_callback(lsp_client_t *client, lsp_client_notification_fn notify_fn, void *user_data) {
    client->notify_fn = notify_fn;
    client->notify_user_data = user_data;
}

static int create_pipes(HANDLE *stdin_pipe, HANDLE *stdout_pipe, HANDLE *child_stdin, HANDLE *child_stdout) {
    SECURITY_ATTRIBUTES sa = {0};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    
    HANDLE stdin_read, stdin_write;
    HANDLE stdout_read, stdout_write;
    
    if (!CreatePipe(&stdin_read, &stdin_write, &sa, 0)) return -1;
    if (!CreatePipe(&stdout_read, &stdout_write, &sa, 0)) return -1;
    
    *stdin_pipe = stdin_write;
    *stdout_pipe = stdout_read;
    *child_stdin = stdin_read;
    *child_stdout = stdout_write;
    
    return 0;
}

int lsp_client_start(lsp_client_t *client, const char *command, char **args, int arg_count, const char *cwd) {
    if (client->state != LSP_SERVER_STATE_STOPPED) {
        lsp_log_error(client, "Client already started");
        return -1;
    }
    
    client->state = LSP_SERVER_STATE_STARTING;
    lsp_log_debug(client, "Starting LSP server");
    
    HANDLE child_stdin, child_stdout;
    if (create_pipes(&client->stdin_pipe, &client->stdout_pipe, &child_stdin, &child_stdout) != 0) {
        lsp_log_error(client, "Failed to create pipes");
        client->state = LSP_SERVER_STATE_ERROR;
        return -1;
    }
    
    STARTUPINFOA si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdInput = child_stdin;
    si.hStdOutput = child_stdout;
    si.hStdError = child_stdout;
    si.wShowWindow = SW_HIDE;
    
    PROCESS_INFORMATION pi = {0};
    
    char cmd_line[1024] = {0};
    strcpy(cmd_line, command);
    for (int i = 0; i < arg_count && i < 30; i++) {
        strcat(cmd_line, " ");
        strcat(cmd_line, args[i]);
    }
    
    BOOL success = CreateProcessA(
        NULL,
        cmd_line,
        NULL,
        NULL,
        TRUE,
        CREATE_NO_WINDOW,
        NULL,
        cwd,
        &si,
        &pi
    );
    
    CloseHandle(child_stdin);
    CloseHandle(child_stdout);
    
    if (!success) {
        lsp_log_error(client, "Failed to start LSP server process");
        CloseHandle(client->stdin_pipe);
        CloseHandle(client->stdout_pipe);
        client->state = LSP_SERVER_STATE_ERROR;
        return -1;
    }
    
    client->process_handle = pi.hProcess;
    CloseHandle(pi.hThread);
    
    ResetEvent(client->stop_event);
    client->read_thread = CreateThread(NULL, 0, read_thread_func, client, 0, NULL);
    
    client->state = LSP_SERVER_STATE_RUNNING;
    lsp_log_debug(client, "LSP server started successfully");
    
    return 0;
}

int lsp_client_initialize(lsp_client_t *client, const char *workspace_root) {
    if (client->state != LSP_SERVER_STATE_RUNNING) {
        lsp_log_error(client, "Client not running");
        return -1;
    }
    
    lsp_log_debug(client, "Initializing LSP server");
    
    char init_params[2048];
    snprintf(init_params, sizeof(init_params),
        "{\"processId\":%d,\"rootPath\":\"%s\",\"rootUri\":\"%s\","
        "\"workspaceFolders\":[{\"uri\":\"%s\",\"name\":\"workspace\"}],"
        "\"capabilities\":{"
        "\"textDocument\":{"
        "\"synchronization\":{\"didSave\":true},"
        "\"publishDiagnostics\":{\"relatedInformation\":true},"
        "\"hover\":{\"dynamicRegistration\":false},"
        "\"definition\":{\"dynamicRegistration\":false,\"linkSupport\":true}"
        "},"
        "\"workspace\":{\"configuration\":false,\"workspaceFolders\":false}}}",
        (int)GetCurrentProcessId(),
        workspace_root,
        path_to_file_uri(workspace_root),
        path_to_file_uri(workspace_root)
    );
    
    char request_json[4096];
    char id_str[32];
    snprintf(id_str, sizeof(id_str), "%llu", (unsigned long long)jsonrpc_generate_id());
    
    jsonrpc_encode_request(request_json, sizeof(request_json), id_str, "initialize", init_params);
    
    DWORD written;
    WriteFile(client->stdin_pipe, request_json, (DWORD)strlen(request_json), &written, NULL);
    WriteFile(client->stdin_pipe, "\r\n\r\n", 4, &written, NULL);
    
    Sleep(500);
    
    char notify_json[256];
    jsonrpc_encode_notification(notify_json, sizeof(notify_json), "initialized", "{}");
    WriteFile(client->stdin_pipe, notify_json, (DWORD)strlen(notify_json), &written, NULL);
    WriteFile(client->stdin_pipe, "\r\n", 2, &written, NULL);
    
    client->is_initialized = true;
    lsp_log_debug(client, "LSP server initialized");
    
    return 0;
}

int lsp_client_stop(lsp_client_t *client) {
    if (client->state == LSP_SERVER_STATE_STOPPED) {
        return 0;
    }
    
    client->state = LSP_SERVER_STATE_STOPPING;
    lsp_log_debug(client, "Stopping LSP server");
    
    if (client->read_thread) {
        SetEvent(client->stop_event);
        WaitForSingleObject(client->read_thread, 1000);
        CloseHandle(client->read_thread);
        client->read_thread = NULL;
    }
    
    if (client->stdin_pipe) {
        const char *shutdown = "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"shutdown\",\"params\":null}\r\n";
        DWORD written;
        WriteFile(client->stdin_pipe, shutdown, (DWORD)strlen(shutdown), &written, NULL);
        
        const char *exit_notif = "{\"jsonrpc\":\"2.0\",\"method\":\"exit\",\"params\":null}\r\n";
        WriteFile(client->stdin_pipe, exit_notif, (DWORD)strlen(exit_notif), &written, NULL);
        
        Sleep(200);
        CloseHandle(client->stdin_pipe);
        client->stdin_pipe = NULL;
    }
    
    if (client->stdout_pipe) {
        CloseHandle(client->stdout_pipe);
        client->stdout_pipe = NULL;
    }
    
    if (client->process_handle) {
        TerminateProcess(client->process_handle, 0);
        CloseHandle(client->process_handle);
        client->process_handle = NULL;
    }
    
    client->state = LSP_SERVER_STATE_STOPPED;
    client->is_initialized = false;
    lsp_log_debug(client, "LSP server stopped");
    
    return 0;
}

bool lsp_client_is_initialized(const lsp_client_t *client) {
    return client->is_initialized;
}

lsp_server_state_t lsp_client_get_state(const lsp_client_t *client) {
    return client->state;
}

int lsp_client_send_request(lsp_client_t *client, const char *method, const char *params_json, char *response_buffer, size_t response_size) {
    if (!client->is_initialized) {
        lsp_log_error(client, "Client not initialized");
        return -1;
    }
    
    char request_json[4096];
    char id_str[32];
    snprintf(id_str, sizeof(id_str), "%llu", (unsigned long long)jsonrpc_generate_id());
    
    jsonrpc_encode_request(request_json, sizeof(request_json), id_str, method, params_json);
    
    DWORD written;
    WriteFile(client->stdin_pipe, request_json, (DWORD)strlen(request_json), &written, NULL);
    WriteFile(client->stdin_pipe, "\r\n", 2, &written, NULL);
    
    return 0;
}

int lsp_client_send_notification(lsp_client_t *client, const char *method, const char *params_json) {
    if (!client->is_initialized || client->state != LSP_SERVER_STATE_RUNNING) {
        return -1;
    }
    
    char notify_json[4096];
    jsonrpc_encode_notification(notify_json, sizeof(notify_json), method, params_json);
    
    DWORD written;
    WriteFile(client->stdin_pipe, notify_json, (DWORD)strlen(notify_json), &written, NULL);
    WriteFile(client->stdin_pipe, "\r\n", 2, &written, NULL);
    
    return 0;
}

int lsp_client_text_document_did_open(lsp_client_t *client, const char *file_path, const char *content, const char *language_id) {
    char params[8192];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\",\"languageId\":\"%s\",\"version\":1,\"text\":\"%s\"}}",
        path_to_file_uri(file_path),
        language_id,
        content
    );
    
    return lsp_client_send_notification(client, "textDocument/didOpen", params);
}

int lsp_client_text_document_did_change(lsp_client_t *client, const char *file_path, const char *content) {
    char params[8192];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\",\"version\":2},\"contentChanges\":[{\"text\":\"%s\"}]}",
        path_to_file_uri(file_path),
        content
    );
    
    return lsp_client_send_notification(client, "textDocument/didChange", params);
}

int lsp_client_text_document_did_save(lsp_client_t *client, const char *file_path) {
    char params[512];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\"}}",
        path_to_file_uri(file_path)
    );
    
    return lsp_client_send_notification(client, "textDocument/didSave", params);
}

int lsp_client_text_document_did_close(lsp_client_t *client, const char *file_path) {
    char params[512];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\"}}",
        path_to_file_uri(file_path)
    );
    
    return lsp_client_send_notification(client, "textDocument/didClose", params);
}

int lsp_client_text_document_completion(lsp_client_t *client, const char *file_path, int line, int character, lsp_completion_list_t *result) {
    if (!client->is_initialized || !result) return -1;
    
    memset(result, 0, sizeof(lsp_completion_list_t));
    
    char params[512];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":%d,\"character\":%d}}",
        path_to_file_uri(file_path), line, character
    );
    
    lsp_client_send_request(client, "textDocument/completion", params, NULL, 0);
    
    return 0;
}

int lsp_client_text_document_definition(lsp_client_t *client, const char *file_path, int line, int character, lsp_definition_result_t *result) {
    if (!client->is_initialized || !result) return -1;
    
    memset(result, 0, sizeof(lsp_definition_result_t));
    
    char params[512];
    snprintf(params, sizeof(params),
        "{\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":%d,\"character\":%d}}",
        path_to_file_uri(file_path), line, character
    );
    
    lsp_client_send_request(client, "textDocument/definition", params, NULL, 0);
    
    return 0;
}

int lsp_client_text_document_diagnostics(lsp_client_t *client, lsp_diagnostic_file_t *files, int *file_count) {
    if (!client->is_initialized || !files || !file_count) return -1;
    
    *file_count = 0;
    return 0;
}

const char *lsp_client_get_capabilities(lsp_client_t *client) {
    return client->capabilities_json;
}

const char *lsp_client_get_last_error(lsp_client_t *client) {
    return client->last_error;
}