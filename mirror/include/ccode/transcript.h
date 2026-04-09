#ifndef CCODE_TRANSCRIPT_H
#define CCODE_TRANSCRIPT_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_TRANSCRIPT_VERSION "2"
#define CCODE_MESSAGE_MAX_CONTENT 65536
#define CCODE_MESSAGE_MAX_ROLE 32

typedef enum {
  CCODE_MESSAGE_ROLE_USER,
  CCODE_MESSAGE_ROLE_ASSISTANT,
  CCODE_MESSAGE_ROLE_SYSTEM
} ccode_message_role_t;

typedef enum {
  CCODE_MESSAGE_TYPE_TEXT,
  CCODE_MESSAGE_TYPE_TOOL_USE,
  CCODE_MESSAGE_TYPE_TOOL_RESULT,
  CCODE_MESSAGE_TYPE_SYSTEM
} ccode_message_type_t;

typedef struct {
  char id[64];
  ccode_message_role_t role;
  ccode_message_type_t type;
  char content[CCODE_MESSAGE_MAX_CONTENT];
  size_t content_length;
  char tool_name[64];
  char tool_use_id[64];
  char timestamp[32];
} ccode_message_t;

typedef struct {
  char session_id[64];
  char session_name[128];
  char model[64];
  char created_at[32];
  char last_updated[32];
  ccode_message_t *messages;
  size_t message_count;
  size_t message_capacity;
} ccode_transcript_t;

ccode_transcript_t *ccode_transcript_create(const char *session_id);
void ccode_transcript_destroy(ccode_transcript_t *transcript);

int ccode_transcript_add_message(ccode_transcript_t *transcript, const ccode_message_t *message);
int ccode_transcript_add_user_message(ccode_transcript_t *transcript, const char *content);
int ccode_transcript_add_assistant_message(ccode_transcript_t *transcript, const char *content);
int ccode_transcript_add_tool_message(ccode_transcript_t *transcript, const char *tool_name, 
                                      const char *tool_use_id, const char *content);

int ccode_transcript_save(ccode_transcript_t *transcript, const char *filepath);
ccode_transcript_t *ccode_transcript_load(const char *filepath);

int ccode_transcript_append_to_file(ccode_transcript_t *transcript, const char *filepath);
int ccode_transcript_load_from_file(ccode_transcript_t *transcript, const char *filepath);

const char *ccode_message_role_to_string(ccode_message_role_t role);
const char *ccode_message_type_to_string(ccode_message_type_t type);

char *ccode_transcript_to_json(const ccode_transcript_t *transcript);
char *ccode_message_to_json(const ccode_message_t *message);

int ccode_transcript_get_recent_messages(const ccode_transcript_t *transcript, 
                                        ccode_message_role_t role,
                                        ccode_message_t **messages,
                                        size_t *count);

#endif
