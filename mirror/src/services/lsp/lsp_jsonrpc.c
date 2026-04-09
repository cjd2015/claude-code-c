#include "lsp_jsonrpc.h"
#include "ccode/utils/stddefs.h"

static uint64_t next_message_id = 1;

uint64_t jsonrpc_generate_id(void) {
    return next_message_id++;
}

jsonrpc_message_t *jsonrpc_message_create(void) {
    jsonrpc_message_t *msg = (jsonrpc_message_t *)calloc(1, sizeof(jsonrpc_message_t));
    return msg;
}

void jsonrpc_message_destroy(jsonrpc_message_t *msg) {
    if (msg) {
        free(msg->method);
        free(msg->id);
        free(msg->params_json);
        free(msg->result_json);
        free(msg->error_message);
        free(msg);
    }
}

static int skip_whitespace(const char *json, size_t len, size_t *pos) {
    while (*pos < len) {
        if (json[*pos] == ' ' || json[*pos] == '\t' || json[*pos] == '\n' || json[*pos] == '\r') {
            (*pos)++;
        } else {
            return 0;
        }
    }
    return -1;
}

static int parse_string(const char *json, size_t len, size_t *pos, char *output, size_t output_size) {
    if (*pos >= len || json[*pos] != '"') return -1;
    (*pos)++;
    
    size_t out_pos = 0;
    while (*pos < len && json[*pos] != '"' && out_pos < output_size - 1) {
        if (json[*pos] == '\\' && *pos + 1 < len) {
            (*pos)++;
            switch (json[*pos]) {
                case 'n': output[out_pos++] = '\n'; break;
                case 'r': output[out_pos++] = '\r'; break;
                case 't': output[out_pos++] = '\t'; break;
                case '\\': output[out_pos++] = '\\'; break;
                case '"': output[out_pos++] = '"'; break;
                default: output[out_pos++] = json[*pos]; break;
            }
        } else {
            output[out_pos++] = json[*pos];
        }
        (*pos)++;
    }
    output[out_pos] = '\0';
    if (*pos < len && json[*pos] == '"') (*pos)++;
    return 0;
}

static int parse_number(const char *json, size_t len, size_t *pos, char *output, size_t output_size) {
    size_t out_pos = 0;
    while (*pos < len && out_pos < output_size - 1) {
        char c = json[*pos];
        if ((c >= '0' && c <= '9') || c == '-' || c == '.' || c == 'e' || c == 'E' || c == '+') {
            output[out_pos++] = c;
            (*pos)++;
        } else {
            break;
        }
    }
    output[out_pos] = '\0';
    return out_pos > 0 ? 0 : -1;
}

int jsonrpc_message_parse(jsonrpc_message_t *msg, const char *json, size_t json_len) {
    size_t pos = 0;
    
    if (skip_whitespace(json, json_len, &pos) != 0) return -1;
    if (pos >= json_len || json[pos] != '{') return -1;
    pos++;
    
    while (pos < json_len) {
        if (skip_whitespace(json, json_len, &pos) != 0) break;
        if (json[pos] == '}') { pos++; break; }
        if (json[pos] != '"') return -1;
        
        char key[64] = {0};
        if (parse_string(json, json_len, &pos, key, sizeof(key)) != 0) return -1;
        
        if (skip_whitespace(json, json_len, &pos) != 0) return -1;
        if (pos >= json_len || json[pos] != ':') return -1;
        pos++;
        
        if (skip_whitespace(json, json_len, &pos) != 0) return -1;
        
        if (strcmp(key, "jsonrpc") == 0) {
            char version[16] = {0};
            if (json[pos] == '"') {
                parse_string(json, json_len, &pos, version, sizeof(version));
            }
        } else if (strcmp(key, "id") == 0) {
            if (json[pos] == '"') {
                char id_str[32] = {0};
                parse_string(json, json_len, &pos, id_str, sizeof(id_str));
                msg->id = strdup(id_str);
            } else {
                char id_num[32] = {0};
                parse_number(json, json_len, &pos, id_num, sizeof(id_num));
                msg->id = strdup(id_num);
            }
        } else if (strcmp(key, "method") == 0) {
            char method[64] = {0};
            if (json[pos] == '"') {
                parse_string(json, json_len, &pos, method, sizeof(method));
                msg->method = strdup(method);
            }
        } else if (strcmp(key, "params") == 0) {
            if (json[pos] == '[' || json[pos] == '{') {
                size_t start = pos;
                int depth = 0;
                char bracket = json[pos];
                depth = 1;
                pos++;
                while (pos < json_len && depth > 0) {
                    if (json[pos] == bracket) depth++;
                    else if (json[pos] == '}' || json[pos] == ']') depth--;
                    pos++;
                }
                size_t params_len = pos - start;
                msg->params_json = (char *)malloc(params_len + 1);
                memcpy(msg->params_json, json + start, params_len);
                msg->params_json[params_len] = '\0';
            }
        } else if (strcmp(key, "result") == 0) {
            if (json[pos] == '[' || json[pos] == '{') {
                size_t start = pos;
                int depth = 0;
                char bracket = json[pos];
                depth = 1;
                pos++;
                while (pos < json_len && depth > 0) {
                    if (json[pos] == bracket) depth++;
                    else if (json[pos] == '}' || json[pos] == ']') depth--;
                    pos++;
                }
                size_t result_len = pos - start;
                msg->result_json = (char *)malloc(result_len + 1);
                memcpy(msg->result_json, json + start, result_len);
                msg->result_json[result_len] = '\0';
            } else if (json[pos] == 'n' && strncmp(json + pos, "null", 4) == 0) {
                msg->result_json = strdup("null");
                pos += 4;
            }
        } else if (strcmp(key, "error") == 0) {
            if (json[pos] == '{') {
                pos++;
                while (pos < json_len) {
                    if (skip_whitespace(json, json_len, &pos) != 0) break;
                    if (json[pos] == '}') { pos++; break; }
                    
                    char err_key[32] = {0};
                    if (json[pos] == '"') {
                        parse_string(json, json_len, &pos, err_key, sizeof(err_key));
                    }
                    if (skip_whitespace(json, json_len, &pos) != 0) return -1;
                    if (pos >= json_len || json[pos] != ':') return -1;
                    pos++;
                    if (skip_whitespace(json, json_len, &pos) != 0) return -1;
                    
                    if (strcmp(err_key, "code") == 0) {
                        char code_str[16] = {0};
                        parse_number(json, json_len, &pos, code_str, sizeof(code_str));
                        msg->error_code = atoi(code_str);
                    } else if (strcmp(err_key, "message") == 0) {
                        char err_msg[256] = {0};
                        if (json[pos] == '"') {
                            parse_string(json, json_len, &pos, err_msg, sizeof(err_msg));
                            msg->error_message = strdup(err_msg);
                        }
                    }
                    
                    if (skip_whitespace(json, json_len, &pos) != 0) break;
                    if (json[pos] == '}') { pos++; break; }
                    if (json[pos] == ',') pos++;
                }
            }
        }
        
        if (skip_whitespace(json, json_len, &pos) != 0) break;
        if (pos < json_len && json[pos] == ',') pos++;
    }
    
    return 0;
}

int jsonrpc_encode_request(char *buffer, size_t buffer_size, const char *id, const char *method, const char *params_json) {
    return snprintf(buffer, buffer_size,
        "{\"jsonrpc\":\"2.0\",\"id\":%s,\"method\":\"%s\",\"params\":%s}",
        id, method, params_json ? params_json : "{}");
}

int jsonrpc_encode_notification(char *buffer, size_t buffer_size, const char *method, const char *params_json) {
    return snprintf(buffer, buffer_size,
        "{\"jsonrpc\":\"2.0\",\"method\":\"%s\",\"params\":%s}",
        method, params_json ? params_json : "{}");
}

int jsonrpc_encode_response(char *buffer, size_t buffer_size, const char *id, const char *result_json) {
    return snprintf(buffer, buffer_size,
        "{\"jsonrpc\":\"2.0\",\"id\":%s,\"result\":%s}",
        id, result_json ? result_json : "null");
}

int jsonrpc_encode_error_response(char *buffer, size_t buffer_size, const char *id, int code, const char *message) {
    return snprintf(buffer, buffer_size,
        "{\"jsonrpc\":\"2.0\",\"id\":%s,\"error\":{\"code\":%d,\"message\":\"%s\"}}",
        id, code, message);
}

jsonrpc_message_type_t jsonrpc_message_get_type(const jsonrpc_message_t *msg) {
    if (msg->method && !msg->id) return JSONRPC_MESSAGE_TYPE_NOTIFICATION;
    if (msg->method && msg->id) return JSONRPC_MESSAGE_TYPE_REQUEST;
    if (msg->result_json || msg->error_message) return JSONRPC_MESSAGE_TYPE_RESPONSE;
    return JSONRPC_MESSAGE_TYPE_REQUEST;
}

const char *jsonrpc_message_get_method(const jsonrpc_message_t *msg) {
    return msg->method;
}

const char *jsonrpc_message_get_id(const jsonrpc_message_t *msg) {
    return msg->id;
}

const char *jsonrpc_message_get_params(const jsonrpc_message_t *msg) {
    return msg->params_json;
}

const char *jsonrpc_message_get_result(const jsonrpc_message_t *msg) {
    return msg->result_json;
}

int jsonrpc_message_get_error_code(const jsonrpc_message_t *msg) {
    return msg->error_code;
}

const char *jsonrpc_message_get_error_message(const jsonrpc_message_t *msg) {
    return msg->error_message;
}