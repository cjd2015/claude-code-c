#include "ccode/query_engine.h"

#include "ccode/generated/manifest_stats.h"

#include "ccode/utils/stddefs.h"

void ccode_query_engine_init(ccode_query_engine_t *engine) {
  if (engine == NULL) {
    return;
  }

  engine->submitted_turns = 0;
}

void ccode_query_engine_shutdown(ccode_query_engine_t *engine) {
  (void)engine;
}

int ccode_query_engine_submit(
  ccode_query_engine_t *engine,
  const char *prompt,
  size_t command_count,
  size_t tool_count
) {
  if (engine == NULL || prompt == NULL || *prompt == '\0') {
    fprintf(stderr, "query-engine: prompt is required\n");
    return 1;
  }

  engine->submitted_turns += 1;

  printf("[query-engine] turn=%zu\n", engine->submitted_turns);
  printf("[query-engine] prompt=%s\n", prompt);
  printf("[query-engine] mapped_modules=%d commands=%zu tools=%zu\n",
         CCODE_PORT_SOURCE_FILE_COUNT,
         command_count,
         tool_count);
  printf("[query-engine] status=stub\n");
  printf("[query-engine] next_step=port QueryEngine.ts main loop, tool calls, and message state\n");
  return 0;
}
