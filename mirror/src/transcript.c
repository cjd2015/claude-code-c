#include "ccode/transcript.h"
#include "cJSON.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

static void ccode_generate_timestamp(char *output, size_t size) {
  time_t now = time(NULL);
  struct tm tm_info;
#ifdef _WIN32
  localtime_s(&tm_info, &now);
#else
  localtime_r(&now, &tm_info);
#endif
  strftime(output, size, "%Y-%m-%dT%H:%M:%S", &tm_info);
}

static void ccode_generate_id(char *output, size_t size) {
  snprintf(output, size, "msg_%llx", (unsigned long long)time(NULL));
}

ccode_transcript_t *ccode_transcript_create(const char *session_id) {
  ccode_transcript_t *transcript = (ccode_transcript_t *)malloc(sizeof(ccode_transcript_t));
  if (!transcript) return NULL;
  
  memset(transcript, 0, sizeof(*transcript));
  
  if (session_id) {
    strncpy(transcript->session_id, session_id, sizeof(transcript->session_id) - 1);
  } else {
    ccode_generate_id(transcript->session_id, sizeof(transcript->session_id));
  }
  
  ccode_generate_timestamp(transcript->created_at, sizeof(transcript->created_at));
  strncpy(transcript->last_updated, transcript->created_at, sizeof(transcript->last_updated) - 1);
  
  transcript->message_capacity = 100;
  transcript->messages = (ccode_message_t *)malloc(sizeof(ccode_message_t) * transcript->message_capacity);
  if (!transcript->messages) {
    free(transcript);
    return NULL;
  }
  
  return transcript;
}

void ccode_transcript_destroy(ccode_transcript_t *transcript) {
  if (transcript) {
    if (transcript->messages) {
      free(transcript->messages);
    }
    free(transcript);
  }
}

int ccode_transcript_add_message(ccode_transcript_t *transcript, const ccode_message_t *message) {
  if (!transcript || !message) return -1;
  
  if (transcript->message_count >= transcript->message_capacity) {
    size_t new_capacity = transcript->message_capacity * 2;
    ccode_message_t *new_messages = (ccode_message_t *)realloc(
      transcript->messages, sizeof(ccode_message_t) * new_capacity);
    if (!new_messages) return -1;
    transcript->messages = new_messages;
    transcript->message_capacity = new_capacity;
  }
  
  transcript->messages[transcript->message_count++] = *message;
  ccode_generate_timestamp(transcript->last_updated, sizeof(transcript->last_updated));
  
  return 0;
}

int ccode_transcript_add_user_message(ccode_transcript_t *transcript, const char *content) {
  if (!transcript || !content) return -1;
  
  ccode_message_t msg = {0};
  ccode_generate_id(msg.id, sizeof(msg.id));
  msg.role = CCODE_MESSAGE_ROLE_USER;
  msg.type = CCODE_MESSAGE_TYPE_TEXT;
  msg.content_length = strlen(content);
  if (msg.content_length >= sizeof(msg.content)) {
    msg.content_length = sizeof(msg.content) - 1;
  }
  strncpy(msg.content, content, msg.content_length);
  msg.content[msg.content_length] = '\0';
  ccode_generate_timestamp(msg.timestamp, sizeof(msg.timestamp));
  
  return ccode_transcript_add_message(transcript, &msg);
}

int ccode_transcript_add_assistant_message(ccode_transcript_t *transcript, const char *content) {
  if (!transcript || !content) return -1;
  
  ccode_message_t msg = {0};
  ccode_generate_id(msg.id, sizeof(msg.id));
  msg.role = CCODE_MESSAGE_ROLE_ASSISTANT;
  msg.type = CCODE_MESSAGE_TYPE_TEXT;
  msg.content_length = strlen(content);
  if (msg.content_length >= sizeof(msg.content)) {
    msg.content_length = sizeof(msg.content) - 1;
  }
  strncpy(msg.content, content, msg.content_length);
  msg.content[msg.content_length] = '\0';
  ccode_generate_timestamp(msg.timestamp, sizeof(msg.timestamp));
  
  return ccode_transcript_add_message(transcript, &msg);
}

int ccode_transcript_add_tool_message(ccode_transcript_t *transcript, const char *tool_name,
                                     const char *tool_use_id, const char *content) {
  if (!transcript || !tool_name) return -1;
  
  ccode_message_t msg = {0};
  ccode_generate_id(msg.id, sizeof(msg.id));
  msg.role = CCODE_MESSAGE_ROLE_ASSISTANT;
  msg.type = CCODE_MESSAGE_TYPE_TOOL_USE;
  
  if (tool_name) {
    strncpy(msg.tool_name, tool_name, sizeof(msg.tool_name) - 1);
  }
  if (tool_use_id) {
    strncpy(msg.tool_use_id, tool_use_id, sizeof(msg.tool_use_id) - 1);
  }
  if (content) {
    msg.content_length = strlen(content);
    if (msg.content_length >= sizeof(msg.content)) {
      msg.content_length = sizeof(msg.content) - 1;
    }
    strncpy(msg.content, content, msg.content_length);
    msg.content[msg.content_length] = '\0';
  }
  
  ccode_generate_timestamp(msg.timestamp, sizeof(msg.timestamp));
  
  return ccode_transcript_add_message(transcript, &msg);
}

const char *ccode_message_role_to_string(ccode_message_role_t role) {
  switch (role) {
    case CCODE_MESSAGE_ROLE_USER: return "user";
    case CCODE_MESSAGE_ROLE_ASSISTANT: return "assistant";
    case CCODE_MESSAGE_ROLE_SYSTEM: return "system";
    default: return "unknown";
  }
}

const char *ccode_message_type_to_string(ccode_message_type_t type) {
  switch (type) {
    case CCODE_MESSAGE_TYPE_TEXT: return "text";
    case CCODE_MESSAGE_TYPE_TOOL_USE: return "tool_use";
    case CCODE_MESSAGE_TYPE_TOOL_RESULT: return "tool_result";
    case CCODE_MESSAGE_TYPE_SYSTEM: return "system";
    default: return "unknown";
  }
}

char *ccode_message_to_json(const ccode_message_t *message) {
  if (!message) return NULL;
  
  cJSON *json = cJSON_CreateObject();
  if (!json) return NULL;
  
  cJSON_AddStringToObject(json, "id", message->id);
  cJSON_AddStringToObject(json, "role", ccode_message_role_to_string(message->role));
  cJSON_AddStringToObject(json, "type", ccode_message_type_to_string(message->type));
  cJSON_AddStringToObject(json, "content", message->content);
  
  if (message->tool_name[0] != '\0') {
    cJSON_AddStringToObject(json, "tool_name", message->tool_name);
  }
  if (message->tool_use_id[0] != '\0') {
    cJSON_AddStringToObject(json, "tool_use_id", message->tool_use_id);
  }
  cJSON_AddStringToObject(json, "timestamp", message->timestamp);
  
  char *json_str = cJSON_Print(json);
  cJSON_Delete(json);
  
  return json_str;
}

char *ccode_transcript_to_json(const ccode_transcript_t *transcript) {
  if (!transcript) return NULL;
  
  cJSON *json = cJSON_CreateObject();
  if (!json) return NULL;
  
  cJSON_AddStringToObject(json, "version", CCODE_TRANSCRIPT_VERSION);
  cJSON_AddStringToObject(json, "session_id", transcript->session_id);
  cJSON_AddStringToObject(json, "session_name", transcript->session_name);
  cJSON_AddStringToObject(json, "model", transcript->model);
  cJSON_AddStringToObject(json, "created_at", transcript->created_at);
  cJSON_AddStringToObject(json, "last_updated", transcript->last_updated);
  
  cJSON *messages_array = cJSON_CreateArray();
  for (size_t i = 0; i < transcript->message_count; i++) {
    char *msg_json = ccode_message_to_json(&transcript->messages[i]);
    if (msg_json) {
      cJSON *msg_obj = cJSON_Parse(msg_json);
      if (msg_obj) {
        cJSON_AddItemToArray(messages_array, msg_obj);
      }
      free(msg_json);
    }
  }
  cJSON_AddItemToObject(json, "messages", messages_array);
  
  char *json_str = cJSON_Print(json);
  cJSON_Delete(json);
  
  return json_str;
}

int ccode_transcript_save(ccode_transcript_t *transcript, const char *filepath) {
  if (!transcript || !filepath) return -1;
  
  FILE *file = fopen(filepath, "w");
  if (!file) return -1;
  
  char *json = ccode_transcript_to_json(transcript);
  if (!json) {
    fclose(file);
    return -1;
  }
  
  fprintf(file, "%s", json);
  free(json);
  fclose(file);
  
  return 0;
}

ccode_transcript_t *ccode_transcript_load(const char *filepath) {
  if (!filepath) return NULL;
  
  FILE *file = fopen(filepath, "r");
  if (!file) return NULL;
  
  fseek(file, 0, SEEK_END);
  long len = ftell(file);
  fseek(file, 0, SEEK_SET);
  
  char *content = (char *)malloc(len + 1);
  if (!content) {
    fclose(file);
    return NULL;
  }
  
  fread(content, 1, len, file);
  content[len] = '\0';
  fclose(file);
  
  cJSON *json = cJSON_Parse(content);
  free(content);
  
  if (!json) return NULL;
  
  ccode_transcript_t *transcript = (ccode_transcript_t *)malloc(sizeof(ccode_transcript_t));
  if (!transcript) {
    cJSON_Delete(json);
    return NULL;
  }
  
  memset(transcript, 0, sizeof(*transcript));
  
  transcript->message_capacity = 100;
  transcript->messages = (ccode_message_t *)malloc(sizeof(ccode_message_t) * transcript->message_capacity);
  if (!transcript->messages) {
    free(transcript);
    cJSON_Delete(json);
    return NULL;
  }
  
  cJSON *session_id = cJSON_GetObjectItem(json, "session_id");
  if (session_id && cJSON_IsString(session_id)) {
    strncpy(transcript->session_id, session_id->valuestring, sizeof(transcript->session_id) - 1);
  }
  
  cJSON *session_name = cJSON_GetObjectItem(json, "session_name");
  if (session_name && cJSON_IsString(session_name)) {
    strncpy(transcript->session_name, session_name->valuestring, sizeof(transcript->session_name) - 1);
  }
  
  cJSON *model = cJSON_GetObjectItem(json, "model");
  if (model && cJSON_IsString(model)) {
    strncpy(transcript->model, model->valuestring, sizeof(transcript->model) - 1);
  }
  
  cJSON *created_at = cJSON_GetObjectItem(json, "created_at");
  if (created_at && cJSON_IsString(created_at)) {
    strncpy(transcript->created_at, created_at->valuestring, sizeof(transcript->created_at) - 1);
  }
  
  cJSON *messages_array = cJSON_GetObjectItem(json, "messages");
  if (cJSON_IsArray(messages_array)) {
    cJSON *msg;
    cJSON_ArrayForEach(msg, messages_array) {
      ccode_message_t message = {0};
      
      cJSON *id = cJSON_GetObjectItem(msg, "id");
      if (id && cJSON_IsString(id)) {
        strncpy(message.id, id->valuestring, sizeof(message.id) - 1);
      }
      
      cJSON *role = cJSON_GetObjectItem(msg, "role");
      if (role && cJSON_IsString(role)) {
        if (strcmp(role->valuestring, "user") == 0) {
          message.role = CCODE_MESSAGE_ROLE_USER;
        } else if (strcmp(role->valuestring, "assistant") == 0) {
          message.role = CCODE_MESSAGE_ROLE_ASSISTANT;
        } else if (strcmp(role->valuestring, "system") == 0) {
          message.role = CCODE_MESSAGE_ROLE_SYSTEM;
        }
      }
      
      cJSON *type = cJSON_GetObjectItem(msg, "type");
      if (type && cJSON_IsString(type)) {
        if (strcmp(type->valuestring, "text") == 0) {
          message.type = CCODE_MESSAGE_TYPE_TEXT;
        } else if (strcmp(type->valuestring, "tool_use") == 0) {
          message.type = CCODE_MESSAGE_TYPE_TOOL_USE;
        } else if (strcmp(type->valuestring, "tool_result") == 0) {
          message.type = CCODE_MESSAGE_TYPE_TOOL_RESULT;
        } else if (strcmp(type->valuestring, "system") == 0) {
          message.type = CCODE_MESSAGE_TYPE_SYSTEM;
        }
      }
      
      cJSON *content = cJSON_GetObjectItem(msg, "content");
      if (content && cJSON_IsString(content)) {
        message.content_length = strlen(content->valuestring);
        if (message.content_length >= sizeof(message.content)) {
          message.content_length = sizeof(message.content) - 1;
        }
        strncpy(message.content, content->valuestring, message.content_length);
        message.content[message.content_length] = '\0';
      }
      
      cJSON *tool_name = cJSON_GetObjectItem(msg, "tool_name");
      if (tool_name && cJSON_IsString(tool_name)) {
        strncpy(message.tool_name, tool_name->valuestring, sizeof(message.tool_name) - 1);
      }
      
      cJSON *tool_use_id = cJSON_GetObjectItem(msg, "tool_use_id");
      if (tool_use_id && cJSON_IsString(tool_use_id)) {
        strncpy(message.tool_use_id, tool_use_id->valuestring, sizeof(message.tool_use_id) - 1);
      }
      
      cJSON *timestamp = cJSON_GetObjectItem(msg, "timestamp");
      if (timestamp && cJSON_IsString(timestamp)) {
        strncpy(message.timestamp, timestamp->valuestring, sizeof(message.timestamp) - 1);
      }
      
      ccode_transcript_add_message(transcript, &message);
    }
  }
  
  cJSON_Delete(json);
  return transcript;
}

int ccode_transcript_append_to_file(ccode_transcript_t *transcript, const char *filepath) {
  if (!transcript || !filepath) return -1;
  
  FILE *file = fopen(filepath, "a");
  if (!file) return -1;
  
  cJSON *json = cJSON_CreateObject();
  cJSON_AddStringToObject(json, "version", CCODE_TRANSCRIPT_VERSION);
  cJSON_AddStringToObject(json, "session_id", transcript->session_id);
  
  if (transcript->message_count > 0) {
    ccode_message_t *last_msg = &transcript->messages[transcript->message_count - 1];
    cJSON_AddStringToObject(json, "id", last_msg->id);
    cJSON_AddStringToObject(json, "role", ccode_message_role_to_string(last_msg->role));
    cJSON_AddStringToObject(json, "type", ccode_message_type_to_string(last_msg->type));
    cJSON_AddStringToObject(json, "content", last_msg->content);
    if (last_msg->tool_name[0] != '\0') {
      cJSON_AddStringToObject(json, "tool_name", last_msg->tool_name);
    }
    if (last_msg->tool_use_id[0] != '\0') {
      cJSON_AddStringToObject(json, "tool_use_id", last_msg->tool_use_id);
    }
    cJSON_AddStringToObject(json, "timestamp", last_msg->timestamp);
  }
  
  char *json_str = cJSON_Print(json);
  if (json_str) {
    fprintf(file, "%s\n", json_str);
    free(json_str);
  }
  
  cJSON_Delete(json);
  fclose(file);
  
  return 0;
}

int ccode_transcript_load_from_file(ccode_transcript_t *transcript, const char *filepath) {
  if (!transcript || !filepath) return -1;
  
  FILE *file = fopen(filepath, "r");
  if (!file) return -1;
  
  char line[65536];
  int count = 0;
  
  while (fgets(line, sizeof(line), file) != NULL) {
    cJSON *json = cJSON_Parse(line);
    if (!json) continue;
    
    ccode_message_t message = {0};
    
    cJSON *id = cJSON_GetObjectItem(json, "id");
    if (id && cJSON_IsString(id)) {
      strncpy(message.id, id->valuestring, sizeof(message.id) - 1);
    }
    
    cJSON *role = cJSON_GetObjectItem(json, "role");
    if (role && cJSON_IsString(role)) {
      if (strcmp(role->valuestring, "user") == 0) {
        message.role = CCODE_MESSAGE_ROLE_USER;
      } else if (strcmp(role->valuestring, "assistant") == 0) {
        message.role = CCODE_MESSAGE_ROLE_ASSISTANT;
      } else if (strcmp(role->valuestring, "system") == 0) {
        message.role = CCODE_MESSAGE_ROLE_SYSTEM;
      }
    }
    
    cJSON *type = cJSON_GetObjectItem(json, "type");
    if (type && cJSON_IsString(type)) {
      if (strcmp(type->valuestring, "text") == 0) {
        message.type = CCODE_MESSAGE_TYPE_TEXT;
      } else if (strcmp(type->valuestring, "tool_use") == 0) {
        message.type = CCODE_MESSAGE_TYPE_TOOL_USE;
      }
    }
    
    cJSON *content = cJSON_GetObjectItem(json, "content");
    if (content && cJSON_IsString(content)) {
      message.content_length = strlen(content->valuestring);
      if (message.content_length >= sizeof(message.content)) {
        message.content_length = sizeof(message.content) - 1;
      }
      strncpy(message.content, content->valuestring, message.content_length);
      message.content[message.content_length] = '\0';
    }
    
    cJSON *tool_name = cJSON_GetObjectItem(json, "tool_name");
    if (tool_name && cJSON_IsString(tool_name)) {
      strncpy(message.tool_name, tool_name->valuestring, sizeof(message.tool_name) - 1);
    }
    
    cJSON *timestamp = cJSON_GetObjectItem(json, "timestamp");
    if (timestamp && cJSON_IsString(timestamp)) {
      strncpy(message.timestamp, timestamp->valuestring, sizeof(message.timestamp) - 1);
    }
    
    ccode_transcript_add_message(transcript, &message);
    count++;
    
    cJSON_Delete(json);
  }
  
  fclose(file);
  return count;
}

int ccode_transcript_get_recent_messages(const ccode_transcript_t *transcript,
                                        ccode_message_role_t role,
                                        ccode_message_t **messages,
                                        size_t *count) {
  if (!transcript || !messages || !count) return -1;
  
  size_t result_count = 0;
  ccode_message_t *result = (ccode_message_t *)malloc(sizeof(ccode_message_t) * transcript->message_count);
  if (!result) return -1;
  
  for (size_t i = 0; i < transcript->message_count; i++) {
    if (transcript->messages[i].role == role) {
      result[result_count++] = transcript->messages[i];
    }
  }
  
  *messages = result;
  *count = result_count;
  
  return 0;
}
