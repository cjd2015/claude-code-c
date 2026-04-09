#ifndef OAUTH_CRYPTO_H
#define OAUTH_CRYPTO_H

#include "oauth_types.h"

char *oauth_generate_code_verifier(void);
char *oauth_generate_code_challenge(const char *verifier);
char *oauth_generate_state(void);

#endif