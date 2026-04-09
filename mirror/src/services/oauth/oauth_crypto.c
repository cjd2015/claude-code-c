#include "oauth_crypto.h"
#include "oauth_types.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

static const char BASE64_URL_TABLE[] = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

static void base64_url_encode(const unsigned char *input, int input_len, char *output) {
    int i, j = 0;
    unsigned int val;
    
    for (i = 0; i < input_len; i += 3) {
        val = input[i] << 16;
        if (i + 1 < input_len) val |= input[i + 1] << 8;
        if (i + 2 < input_len) val |= input[i + 2];
        
        output[j++] = BASE64_URL_TABLE[(val >> 18) & 0x3F];
        output[j++] = BASE64_URL_TABLE[(val >> 12) & 0x3F];
        if (i + 1 < input_len) output[j++] = BASE64_URL_TABLE[(val >> 6) & 0x3F];
        if (i + 2 < input_len) output[j++] = BASE64_URL_TABLE[val & 0x3F];
    }
    output[j] = '\0';
}

static void generate_random_bytes(unsigned char *buffer, size_t len) {
#ifdef _WIN32
    HCRYPTPROV prov;
    if (CryptAcquireContext(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        CryptGenRandom(prov, (DWORD)len, buffer);
        CryptReleaseContext(prov, 0);
    }
#else
    getrandom(buffer, len, 0);
#endif
}

char *oauth_generate_code_verifier(void) {
    unsigned char random[32];
    generate_random_bytes(random, sizeof(random));
    
    char *result = (char *)malloc(64);
    if (result == NULL) return NULL;
    
    base64_url_encode(random, 32, result);
    return result;
}

char *oauth_generate_code_challenge(const char *verifier) {
    if (verifier == NULL) return NULL;
    
    // SHA256 hash
    unsigned char hash[32];
    
#ifdef _WIN32
    HCRYPTPROV prov;
    HCRYPTHASH hash_obj;
    if (CryptAcquireContext(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        if (CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hash_obj)) {
            CryptHashData(hash_obj, (BYTE *)verifier, (DWORD)strlen(verifier), 0);
            DWORD hash_len = 32;
            CryptGetHashParam(hash_obj, HP_HASHVALUE, hash, &hash_len, 0);
            CryptDestroyHash(hash_obj);
        }
        CryptReleaseContext(prov, 0);
    }
#else
    // Use SHA256 - simplified, would use proper SHA256 implementation
    memset(hash, 0, 32);
#endif
    
    char *result = (char *)malloc(64);
    if (result == NULL) return NULL;
    
    base64_url_encode(hash, 32, result);
    return result;
}

char *oauth_generate_state(void) {
    unsigned char random[32];
    generate_random_bytes(random, sizeof(random));
    
    char *result = (char *)malloc(64);
    if (result == NULL) return NULL;
    
    base64_url_encode(random, 32, result);
    return result;
}