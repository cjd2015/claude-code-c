#include "ccode/stream.h"
#include "ccode/utils/stddefs.h"

struct ccode_stream {
  ccode_stream_callback_t callback;
  void *user_data;
  void (*text_callback)(const char *text, size_t len, void *data);
  void *text_user_data;
  
  char partial_line[CCODE_STREAM_MAX_EVENT_SIZE];
  size_t partial_len;
  
  int in_content_block;
  char current_block_type[32];
  char accumulated_text[65536];
  size_t accumulated_len;
};

ccode_stream_t *ccode_stream_create(ccode_stream_callback_t callback, void *user_data) {
  ccode_stream_t *stream = (ccode_stream_t *)malloc(sizeof(ccode_stream_t));
  if (!stream) return NULL;
  
  memset(stream, 0, sizeof(*stream));
  stream->callback = callback;
  stream->user_data = user_data;
  
  return stream;
}

void ccode_stream_destroy(ccode_stream_t *stream) {
  if (stream) {
    free(stream);
  }
}

void ccode_stream_set_text_callback(ccode_stream_t *stream, 
                                   void (*callback)(const char *text, size_t len, void *data), 
                                   void *user_data) {
  if (stream) {
    stream->text_callback = callback;
    stream->text_user_data = user_data;
  }
}

static int parse_sse_line(const char *line, char *out_key, char *out_value, size_t max_len) {
  if (!line || *line == '\0' || *line == ':') {
    return 0;
  }
  
  const char *colon = strchr(line, ':');
  if (!colon) return 0;
  
  size_t key_len = colon - line;
  if (key_len > 31) key_len = 31;
  strncpy(out_key, line, key_len);
  out_key[key_len] = '\0';
  
  colon++;
  while (*colon == ' ') colon++;
  
  size_t val_len = strlen(colon);
  if (val_len > max_len - 1) val_len = max_len - 1;
  strncpy(out_value, colon, val_len);
  out_value[val_len] = '\0';
  
  return 1;
}

static void emit_text_delta(ccode_stream_t *stream, const char *text, size_t len) {
  if (stream->text_callback && len > 0) {
    stream->text_callback(text, len, stream->text_user_data);
  }
  
  if (stream->callback) {
    ccode_stream_event_t event = {0};
    event.type = CCODE_STREAM_EVENT_TEXT;
    if (len < sizeof(event.delta_text)) {
      memcpy(event.delta_text, text, len);
      event.delta_text[len] = '\0';
      event.delta_length = len;
    }
    stream->callback(&event, stream->user_data);
  }
  
  if (stream->accumulated_len + len < sizeof(stream->accumulated_text)) {
    memcpy(stream->accumulated_text + stream->accumulated_len, text, len);
    stream->accumulated_len += len;
  }
}

static int parse_and_process_sse_event(ccode_stream_t *stream, const char *event_type, 
                                        const char *data) {
  if (!event_type || !data) return 0;
  
  if (strcmp(event_type, "message_start") == 0) {
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_MESSAGE_START;
      strncpy(event.data, data, sizeof(event.data) - 1);
      stream->callback(&event, stream->user_data);
    }
  }
  else if (strcmp(event_type, "content_block_start") == 0) {
    stream->in_content_block = 1;
    strncpy(stream->current_block_type, "unknown", sizeof(stream->current_block_type) - 1);
    
    const char *type_start = strstr(data, "\"type\":\"");
    if (type_start) {
      type_start += 8;
      const char *type_end = strchr(type_start, '"');
      if (type_end) {
        size_t type_len = type_end - type_start;
        if (type_len < sizeof(stream->current_block_type)) {
          strncpy(stream->current_block_type, type_start, type_len);
          stream->current_block_type[type_len] = '\0';
        }
      }
    }
    
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_CONTENT_BLOCK_START;
      strncpy(event.content_type, stream->current_block_type, sizeof(event.content_type) - 1);
      strncpy(event.data, data, sizeof(event.data) - 1);
      stream->callback(&event, stream->user_data);
    }
  }
  else if (strcmp(event_type, "content_block_delta") == 0) {
    const char *delta_start = strstr(data, "\"delta\":{");
    if (delta_start) {
      delta_start += 8;
      
      if (strstr(delta_start, "\"type\":\"text_delta\"") || 
          strstr(delta_start, "\"text_delta\":")) {
        const char *text_start = strstr(delta_start, "\"text\":\"");
        if (text_start) {
          text_start += 8;
          const char *text_end = strchr(text_start, '"');
          if (text_end) {
            size_t text_len = text_end - text_start;
            emit_text_delta(stream, text_start, text_len);
          }
        } else {
          const char *json_start = strchr(delta_start, ':');
          if (json_start) {
            json_start++;
            while (*json_start == ' ') json_start++;
            if (*json_start == '{') {
              json_start++;
              const char *json_end = strchr(json_start, '}');
              if (json_end) {
                size_t json_len = json_end - json_start;
                char *json_text = malloc(json_len + 1);
                if (json_text) {
                  memcpy(json_text, json_start, json_len);
                  json_text[json_len] = '\0';
                  
                  const char *text_val = strstr(json_text, "\"text\":\"");
                  if (text_val) {
                    text_val += 8;
                    const char *text_end = strchr(text_val, '"');
                    if (text_end) {
                      size_t text_len = text_end - text_val;
                      emit_text_delta(stream, text_val, text_len);
                    }
                  }
                  free(json_text);
                }
              }
            }
          }
        }
      }
      else if (strstr(delta_start, "\"type\":\"thinking_delta\"") ||
               strstr(delta_start, "\"thinking_delta\":")) {
      }
    }
    
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_CONTENT_BLOCK_DELTA;
      strncpy(event.data, data, sizeof(event.data) - 1);
      stream->callback(&event, stream->user_data);
    }
  }
  else if (strcmp(event_type, "content_block_stop") == 0) {
    stream->in_content_block = 0;
    
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_CONTENT_BLOCK_STOP;
      stream->callback(&event, stream->user_data);
    }
  }
  else if (strcmp(event_type, "message_delta") == 0) {
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_MESSAGE_DELTA;
      strncpy(event.data, data, sizeof(event.data) - 1);
      stream->callback(&event, stream->user_data);
    }
  }
  else if (strcmp(event_type, "message_stop") == 0) {
    if (stream->callback) {
      ccode_stream_event_t event = {0};
      event.type = CCODE_STREAM_EVENT_MESSAGE_STOP;
      stream->callback(&event, stream->user_data);
    }
  }
  
  return 0;
}

int ccode_stream_process_chunk(ccode_stream_t *stream, const char *chunk, size_t length) {
  if (!stream || !chunk || length == 0) return -1;
  
  for (size_t i = 0; i < length; i++) {
    if (chunk[i] == '\n' || chunk[i] == '\r') {
      if (stream->partial_len > 0) {
        stream->partial_line[stream->partial_len] = '\0';
        
        char key[32] = {0};
        char value[CCODE_STREAM_MAX_EVENT_SIZE] = {0};
        
        if (parse_sse_line(stream->partial_line, key, value, sizeof(value))) {
          if (strcmp(key, "event") == 0) {
            stream->current_block_type[0] = '\0';
          }
          else if (strcmp(key, "data") == 0) {
            parse_and_process_sse_event(stream, stream->current_block_type[0] ? 
                                        stream->current_block_type : "unknown", value);
          }
        }
        
        stream->partial_len = 0;
      }
    } else {
      if (stream->partial_len < sizeof(stream->partial_line) - 1) {
        stream->partial_line[stream->partial_len++] = chunk[i];
      }
    }
  }
  
  return 0;
}

int ccode_stream_finalize(ccode_stream_t *stream) {
  if (!stream) return -1;
  
  if (stream->partial_len > 0) {
    stream->partial_line[stream->partial_len] = '\0';
    
    char key[32] = {0};
    char value[CCODE_STREAM_MAX_EVENT_SIZE] = {0};
    
    if (parse_sse_line(stream->partial_line, key, value, sizeof(value))) {
      if (strcmp(key, "data") == 0) {
        parse_and_process_sse_event(stream, stream->current_block_type, value);
      }
    }
    
    stream->partial_len = 0;
  }
  
  if (stream->callback) {
    ccode_stream_event_t event = {0};
    event.type = CCODE_STREAM_EVENT_MESSAGE_STOP;
    if (stream->accumulated_len > 0) {
      event.data_length = stream->accumulated_len;
    }
    stream->callback(&event, stream->user_data);
  }
  
  return 0;
}

struct ccode_chunk_buffer {
  char data[65536];
  size_t length;
  size_t read_pos;
};

ccode_chunk_buffer_t *ccode_chunk_buffer_create(void) {
  ccode_chunk_buffer_t *buf = (ccode_chunk_buffer_t *)malloc(sizeof(ccode_chunk_buffer_t));
  if (!buf) return NULL;
  memset(buf, 0, sizeof(*buf));
  return buf;
}

void ccode_chunk_buffer_destroy(ccode_chunk_buffer_t *buf) {
  free(buf);
}

void ccode_chunk_buffer_append(ccode_chunk_buffer_t *buf, const char *data, size_t len) {
  if (!buf || !data || len == 0) return;
  
  if (buf->length + len < sizeof(buf->data)) {
    memcpy(buf->data + buf->length, data, len);
    buf->length += len;
  }
}

int ccode_chunk_buffer_has_line(ccode_chunk_buffer_t *buf) {
  if (!buf) return 0;
  
  for (size_t i = buf->read_pos; i < buf->length; i++) {
    if (buf->data[i] == '\n' || buf->data[i] == '\r') {
      return 1;
    }
  }
  return 0;
}

char *ccode_chunk_buffer_get_line(ccode_chunk_buffer_t *buf) {
  if (!buf) return NULL;
  
  static char line[4096];
  size_t line_len = 0;
  
  while (buf->read_pos < buf->length && line_len < sizeof(line) - 1) {
    char c = buf->data[buf->read_pos++];
    if (c == '\n' || c == '\r') {
      if (line_len > 0 && buf->data[buf->read_pos - 2] == '\r' && c == '\n') {
        line_len--;
      }
      break;
    }
    line[line_len++] = c;
  }
  
  line[line_len] = '\0';
  return line_len > 0 ? line : NULL;
}

void ccode_chunk_buffer_clear(ccode_chunk_buffer_t *buf) {
  if (!buf) return;
  buf->length = 0;
  buf->read_pos = 0;
}
