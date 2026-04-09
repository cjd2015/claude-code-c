#include "lsp_manager.h"
#include "lsp_client.h"
#include "ccode/utils/stddefs.h"

typedef struct {
    char server_name[64];
    lsp_server_config_t config;
    lsp_client_t *client;
    bool is_running;
} server_instance_t;

struct lsp_server_manager {
    server_instance_t servers[LSP_MAX_SERVERS];
    int server_count;
    
    char extension_map[256][32];
    char server_for_extension[256][64];
    int extension_count;
    
    char open_files[256][512];
    char open_file_server[256][64];
    int open_file_count;
};

static const char *get_extension(const char *file_path) {
    static char ext[32] = {0};
    const char *dot = strrchr(file_path, '.');
    if (dot) {
        strncpy(ext, dot + 1, sizeof(ext) - 1);
        for (int i = 0; ext[i]; i++) {
            ext[i] = (char)tolower((unsigned char)ext[i]);
        }
    }
    return ext;
}

static const char *get_language_for_extension(const char *ext) {
    if (strcmp(ext, "ts") == 0 || strcmp(ext, "tsx") == 0) return "typescript";
    if (strcmp(ext, "js") == 0 || strcmp(ext, "jsx") == 0) return "javascript";
    if (strcmp(ext, "py") == 0) return "python";
    if (strcmp(ext, "rs") == 0) return "rust";
    if (strcmp(ext, "go") == 0) return "go";
    if (strcmp(ext, "cpp") == 0 || strcmp(ext, "cc") == 0 || strcmp(ext, "cxx") == 0) return "cpp";
    if (strcmp(ext, "c") == 0) return "c";
    if (strcmp(ext, "java") == 0) return "java";
    if (strcmp(ext, "cs") == 0) return "csharp";
    if (strcmp(ext, "rb") == 0) return "ruby";
    if (strcmp(ext, "php") == 0) return "php";
    if (strcmp(ext, "json") == 0) return "json";
    if (strcmp(ext, "html") == 0) return "html";
    if (strcmp(ext, "css") == 0) return "css";
    return "plaintext";
}

lsp_server_manager_t *lsp_manager_create(void) {
    lsp_server_manager_t *manager = (lsp_server_manager_t *)calloc(1, sizeof(lsp_server_manager_t));
    return manager;
}

void lsp_manager_destroy(lsp_server_manager_t *manager) {
    if (!manager) return;
    
    lsp_manager_shutdown(manager);
    free(manager);
}

int lsp_manager_initialize(lsp_server_manager_t *manager) {
    if (!manager) return -1;
    
    return 0;
}

int lsp_manager_shutdown(lsp_server_manager_t *manager) {
    if (!manager) return -1;
    
    for (int i = 0; i < manager->server_count; i++) {
        if (manager->servers[i].client) {
            lsp_client_destroy(manager->servers[i].client);
            manager->servers[i].client = NULL;
        }
    }
    manager->server_count = 0;
    manager->open_file_count = 0;
    
    return 0;
}

lsp_client_t *lsp_manager_get_server(lsp_server_manager_t *manager, const char *file_path) {
    if (!manager || !file_path) return NULL;
    
    const char *ext = get_extension(file_path);
    if (ext[0] == '\0') return NULL;
    
    for (int i = 0; i < manager->server_count; i++) {
        if (manager->servers[i].is_running && manager->servers[i].client) {
            return manager->servers[i].client;
        }
    }
    
    return NULL;
}

lsp_client_t *lsp_manager_ensure_server(lsp_server_manager_t *manager, const char *file_path) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (client) return client;
    
    const char *ext = get_extension(file_path);
    const char *lang = get_language_for_extension(ext);
    
    for (int i = 0; i < manager->server_count; i++) {
        if (manager->servers[i].is_running && manager->servers[i].client) {
            return manager->servers[i].client;
        }
    }
    
    return NULL;
}

int lsp_manager_send_request(lsp_server_manager_t *manager, const char *file_path, const char *method, const char *params_json, char *response, size_t response_size) {
    lsp_client_t *client = lsp_manager_ensure_server(manager, file_path);
    if (!client) return -1;
    
    return lsp_client_send_request(client, method, params_json, response, response_size);
}

int lsp_manager_send_notification(lsp_server_manager_t *manager, const char *file_path, const char *method, const char *params_json) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) return -1;
    
    return lsp_client_send_notification(client, method, params_json);
}

int lsp_manager_open_file(lsp_server_manager_t *manager, const char *file_path, const char *content, const char *language_id) {
    lsp_client_t *client = lsp_manager_ensure_server(manager, file_path);
    if (!client) return -1;
    
    const char *lang = language_id;
    if (!lang || lang[0] == '\0') {
        const char *ext = get_extension(file_path);
        lang = get_language_for_extension(ext);
    }
    
    strncpy(manager->open_files[manager->open_file_count], file_path, sizeof(manager->open_files[0]) - 1);
    manager->open_file_count++;
    
    return lsp_client_text_document_did_open(client, file_path, content, lang);
}

int lsp_manager_change_file(lsp_server_manager_t *manager, const char *file_path, const char *content) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) {
        return lsp_manager_open_file(manager, file_path, content, NULL);
    }
    
    return lsp_client_text_document_did_change(client, file_path, content);
}

int lsp_manager_save_file(lsp_server_manager_t *manager, const char *file_path) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) return -1;
    
    return lsp_client_text_document_did_save(client, file_path);
}

int lsp_manager_close_file(lsp_server_manager_t *manager, const char *file_path) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) return -1;
    
    for (int i = 0; i < manager->open_file_count; i++) {
        if (strcmp(manager->open_files[i], file_path) == 0) {
            for (int j = i; j < manager->open_file_count - 1; j++) {
                strcpy(manager->open_files[j], manager->open_files[j + 1]);
            }
            manager->open_file_count--;
            break;
        }
    }
    
    return lsp_client_text_document_did_close(client, file_path);
}

int lsp_manager_completion(lsp_server_manager_t *manager, const char *file_path, int line, int character, lsp_completion_list_t *result) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) return -1;
    
    return lsp_client_text_document_completion(client, file_path, line, character, result);
}

int lsp_manager_definition(lsp_server_manager_t *manager, const char *file_path, int line, int character, lsp_definition_result_t *result) {
    lsp_client_t *client = lsp_manager_get_server(manager, file_path);
    if (!client) return -1;
    
    return lsp_client_text_document_definition(client, file_path, line, character, result);
}

int lsp_manager_diagnostics(lsp_server_manager_t *manager, lsp_diagnostic_file_t *files, int *file_count) {
    if (!manager || !files || !file_count) return -1;
    
    *file_count = 0;
    
    for (int i = 0; i < manager->server_count; i++) {
        if (manager->servers[i].is_running && manager->servers[i].client) {
            lsp_diagnostic_file_t server_files[10];
            int server_file_count = 0;
            
            if (lsp_client_text_document_diagnostics(manager->servers[i].client, server_files, &server_file_count) == 0) {
                for (int j = 0; j < server_file_count && *file_count < 10; j++) {
                    files[*file_count] = server_files[j];
                    (*file_count)++;
                }
            }
        }
    }
    
    return 0;
}

bool lsp_manager_is_file_open(lsp_server_manager_t *manager, const char *file_path) {
    if (!manager || !file_path) return false;
    
    for (int i = 0; i < manager->open_file_count; i++) {
        if (strcmp(manager->open_files[i], file_path) == 0) {
            return true;
        }
    }
    return false;
}