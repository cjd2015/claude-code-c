#ifndef CCODE_CODEGEN_H
#define CCODE_CODEGEN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Code generation engine handle
 */
typedef struct ccode_codegen_engine ccode_codegen_engine_t;

/**
 * @brief Programming language types
 */
typedef enum {
    CCODE_LANG_PYTHON = 0,
    CCODE_LANG_JAVASCRIPT,
    CCODE_LANG_TYPESCRIPT,
    CCODE_LANG_JAVA,
    CCODE_LANG_CPP,
    CCODE_LANG_C,
    CCODE_LANG_GO,
    CCODE_LANG_RUST,
    CCODE_LANG_SQL,
    CCODE_LANG_HTML,
    CCODE_LANG_CSS,
    CCODE_LANG_JSON,
    CCODE_LANG_YAML,
    CCODE_LANG_MARKDOWN,
    CCODE_LANG_UNKNOWN
} ccode_language_t;

/**
 * @brief Code generation options
 */
typedef struct {
    /** @brief Target programming language */
    ccode_language_t language;
    
    /** @brief Code style (0=compact, 1=standard, 2=verbose) */
    int style;
    
    /** @brief Include comments */
    int include_comments;
    
    /** @brief Include test code */
    int include_tests;
    
    /** @brief Include documentation */
    int include_docs;
    
    /** @brief Code quality level (0-100) */
    int quality_level;
} ccode_codegen_options_t;

/**
 * @brief Code generation result
 */
typedef struct {
    /** @brief Generated code */
    char *code;
    
    /** @brief Code length */
    size_t code_length;
    
    /** @brief Generation status (0=success, other=error code) */
    int status;
    
    /** @brief Error message (if status != 0) */
    char *error_message;
    
    /** @brief Generation time (milliseconds) */
    long long generation_time_ms;
    
    /** @brief Code quality score (0-100) */
    int quality_score;
} ccode_codegen_result_t;

/**
 * @brief Code analysis result
 */
typedef struct {
    /** @brief Code complexity score */
    int complexity_score;
    
    /** @brief Code quality score */
    int quality_score;
    
    /** @brief Security risk score (0-100, higher is safer) */
    int security_score;
    
    /** @brief Performance score */
    int performance_score;
    
    /** @brief Suggested improvements */
    char **suggestions;
    
    /** @brief Number of suggestions */
    size_t suggestion_count;
} ccode_code_analysis_t;

/**
 * @brief Initialize code generation engine
 * 
 * @param engine Engine handle pointer
 * @return int 0=success, other=error code
 */
int ccode_codegen_engine_init(ccode_codegen_engine_t **engine);

/**
 * @brief Destroy code generation engine
 * 
 * @param engine Engine handle
 */
void ccode_codegen_engine_destroy(ccode_codegen_engine_t *engine);

/**
 * @brief Generate code
 * 
 * @param engine Engine handle
 * @param prompt User prompt
 * @param context Context information
 * @param options Generation options
 * @param result Generation result
 * @return int 0=success, other=error code
 */
int ccode_codegen_generate(
    ccode_codegen_engine_t *engine,
    const char *prompt,
    const char *context,
    const ccode_codegen_options_t *options,
    ccode_codegen_result_t *result
);

/**
 * @brief Analyze code
 * 
 * @param engine Engine handle
 * @param code Code to analyze
 * @param language Code language
 * @param analysis Analysis result
 * @return int 0=success, other=error code
 */
int ccode_codegen_analyze(
    ccode_codegen_engine_t *engine,
    const char *code,
    ccode_language_t language,
    ccode_code_analysis_t *analysis
);

/**
 * @brief Optimize code
 * 
 * @param engine Engine handle
 * @param code Code to optimize
 * @param language Code language
 * @param optimization_level Optimization level (0-100)
 * @param result Optimization result
 * @return int 0=success, other=error code
 */
int ccode_codegen_optimize(
    ccode_codegen_engine_t *engine,
    const char *code,
    ccode_language_t language,
    int optimization_level,
    ccode_codegen_result_t *result
);

/**
 * @brief Translate programming language
 * 
 * @param engine Engine handle
 * @param code Source code
 * @param source_lang Source language
 * @param target_lang Target language
 * @param result Translation result
 * @return int 0=success, other=error code
 */
int ccode_codegen_translate(
    ccode_codegen_engine_t *engine,
    const char *code,
    ccode_language_t source_lang,
    ccode_language_t target_lang,
    ccode_codegen_result_t *result
);

/**
 * @brief Get language name
 * 
 * @param language Language type
 * @return const char* Language name
 */
const char *ccode_codegen_language_name(ccode_language_t language);

/**
 * @brief Get language type from file extension
 * 
 * @param extension File extension (e.g., ".py", ".js")
 * @return ccode_language_t Language type
 */
ccode_language_t ccode_codegen_language_from_extension(const char *extension);

/**
 * @brief Free code generation result memory
 * 
 * @param result Generation result
 */
void ccode_codegen_result_free(ccode_codegen_result_t *result);

/**
 * @brief Free code analysis result memory
 * 
 * @param analysis Analysis result
 */
void ccode_codegen_analysis_free(ccode_code_analysis_t *analysis);

#ifdef __cplusplus
}
#endif

#endif // CCODE_CODEGEN_H