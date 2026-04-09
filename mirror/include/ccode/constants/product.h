#ifndef CCODE_CONSTANTS_PRODUCT_H
#define CCODE_CONSTANTS_PRODUCT_H

#define PRODUCT_URL "https://claude.com/claude-code"
#define CLAUDE_AI_BASE_URL "https://claude.ai"
#define CLAUDE_AI_STAGING_BASE_URL "https://claude-ai.staging.ant.dev"
#define CLAUDE_AI_LOCAL_BASE_URL "http://localhost:4000"

int ccode_is_remote_session_staging(const char *session_id, const char *ingress_url);
int ccode_is_remote_session_local(const char *session_id, const char *ingress_url);
const char *ccode_get_claude_ai_base_url(const char *session_id, const char *ingress_url);
const char *ccode_get_remote_session_url(const char *session_id, const char *ingress_url, char *output, size_t output_size);

#endif