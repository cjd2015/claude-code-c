#ifndef CCODE_TYPES_APP_STATE_H
#define CCODE_TYPES_APP_STATE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  int loading;
  int error;
  char error_message[256];
  int authenticated;
  int has_api_key;
  int streaming;
  int prompt_count;
  int tool_suggested;
  char suggested_tool[64];
  int transcript_messages;
} ccode_app_state_t;

typedef struct {
  int prompt_submitted;
  int tool_suggested;
  const char *suggested_tool;
  int transcript_messages;
} ccode_app_state_transition_t;

#ifdef __cplusplus
}
#endif

#endif