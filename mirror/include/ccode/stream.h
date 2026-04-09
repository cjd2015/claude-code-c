#ifndef CCODE_STREAM_H
#define CCODE_STREAM_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_STREAM_MAX_EVENT_SIZE 4096

typedef enum {
  CCODE_STREAM_EVENT_MESSAGE_START,
  CCODE_STREAM_EVENT_CONTENT_BLOCK_START,
  CCODE_STREAM_EVENT_CONTENT_BLOCK_DELTA,
  CCODE_STREAM_EVENT_CONTENT_BLOCK_STOP,
  CCODE_STREAM_EVENT_MESSAGE_DELTA,
  CCODE_STREAM_EVENT_MESSAGE_STOP,
  CCODE_STREAM_EVENT_ERROR,
  CCODE_STREAM_EVENT_TEXT
} ccode_stream_event_type_t;

typedef struct {
  ccode_stream_event_type_t type;
  char data[CCODE_STREAM_MAX_EVENT_SIZE];
  size_t data_length;
  char content_type[32];
  char delta_text[CCODE_STREAM_MAX_EVENT_SIZE];
  size_t delta_length;
} ccode_stream_event_t;

typedef void (*ccode_stream_callback_t)(const ccode_stream_event_t *event, void *user_data);

typedef struct ccode_stream ccode_stream_t;

ccode_stream_t *ccode_stream_create(ccode_stream_callback_t callback, void *user_data);
void ccode_stream_destroy(ccode_stream_t *stream);

int ccode_stream_process_chunk(ccode_stream_t *stream, const char *chunk, size_t length);
int ccode_stream_finalize(ccode_stream_t *stream);

void ccode_stream_set_text_callback(ccode_stream_t *stream, void (*callback)(const char *text, size_t len, void *data), void *user_data);

typedef struct ccode_chunk_buffer ccode_chunk_buffer_t;
ccode_chunk_buffer_t *ccode_chunk_buffer_create(void);
void ccode_chunk_buffer_destroy(ccode_chunk_buffer_t *buf);
void ccode_chunk_buffer_append(ccode_chunk_buffer_t *buf, const char *data, size_t len);
int ccode_chunk_buffer_has_line(ccode_chunk_buffer_t *buf);
char *ccode_chunk_buffer_get_line(ccode_chunk_buffer_t *buf);
void ccode_chunk_buffer_clear(ccode_chunk_buffer_t *buf);

#endif
