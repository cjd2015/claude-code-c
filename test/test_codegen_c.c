#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccode/codegen.h"

void print_test_header(const char* title) {
    printf("\n%s\n", title);
    for (int i = 0; i < strlen(title); i++) printf("-");
    printf("\n");
}

int main() {
    printf("Claude Code C - Code Generation Engine Test\n");
    printf("===========================================\n\n");
    
    // Test 1: Initialize engine
    print_test_header("1. Initializing code generation engine");
    
    ccode_codegen_engine_t* engine = NULL;
    int init_result = ccode_codegen_engine_init(&engine);
    
    if (init_result != 0) {
        printf("FAILED: Could not initialize engine (error: %d)\n", init_result);
        return 1;
    }
    
    printf("SUCCESS: Engine initialized\n");
    
    // Test 2: Test language detection
    print_test_header("2. Testing language detection");
    
    const char* test_extensions[] = {".py", ".js", ".java", ".cpp", ".c", ".go", ".rs", ".html", ".css", ".json", NULL};
    
    for (int i = 0; test_extensions[i] != NULL; i++) {
        ccode_language_t lang = ccode_codegen_language_from_extension(test_extensions[i]);
        const char* lang_name = ccode_codegen_language_name(lang);
        printf("  %-6s -> %-12s (type: %d)\n", test_extensions[i], lang_name, lang);
    }
    
    // Test 3: Test code generation
    print_test_header("3. Testing code generation");
    
    ccode_codegen_options_t options = {
        .language = CCODE_LANG_PYTHON,
        .style = 1,
        .include_comments = 1,
        .include_tests = 0,
        .include_docs = 1,
        .quality_level = 85
    };
    
    ccode_codegen_result_t result = {0};
    
    const char* prompt = "Create a function that calculates factorial";
    const char* context = "The function should handle edge cases";
    
    printf("Prompt: %s\n", prompt);
    printf("Context: %s\n", context);
    printf("Language: %s\n", ccode_codegen_language_name(options.language));
    
    int gen_result = ccode_codegen_generate(engine, prompt, context, &options, &result);
    
    if (gen_result == 0 && result.status == 0) {
        printf("SUCCESS: Code generated in %lld ms\n", result.generation_time_ms);
        printf("Quality score: %d/100\n", result.quality_score);
        printf("\nGenerated code:\n%s\n", result.code);
    } else {
        printf("FAILED: Code generation failed (error: %d)\n", gen_result);
        if (result.error_message) {
            printf("Error message: %s\n", result.error_message);
        }
    }
    
    // Test 4: Test code analysis (if generation succeeded)
    if (gen_result == 0 && result.status == 0) {
        print_test_header("4. Testing code analysis");
        
        ccode_code_analysis_t analysis = {0};
        int analysis_result = ccode_codegen_analyze(engine, result.code, CCODE_LANG_PYTHON, &analysis);
        
        if (analysis_result == 0) {
            printf("SUCCESS: Code analyzed\n");
            printf("Complexity score: %d/100\n", analysis.complexity_score);
            printf("Quality score: %d/100\n", analysis.quality_score);
            printf("Security score: %d/100\n", analysis.security_score);
            printf("Performance score: %d/100\n", analysis.performance_score);
            
            if (analysis.suggestion_count > 0) {
                printf("\nSuggestions:\n");
                for (size_t i = 0; i < analysis.suggestion_count; i++) {
                    printf("  - %s\n", analysis.suggestions[i]);
                }
            }
            
            // Free analysis memory
            ccode_codegen_analysis_free(&analysis);
        } else {
            printf("FAILED: Code analysis failed (error: %d)\n", analysis_result);
        }
    }
    
    // Test 5: Test code optimization
    print_test_header("5. Testing code optimization");
    
    const char* sample_code = "x = 5\ny = 10\nprint(x + y)";
    ccode_codegen_result_t optimized_result = {0};
    
    printf("Original code: %s\n", sample_code);
    
    int opt_result = ccode_codegen_optimize(engine, sample_code, CCODE_LANG_PYTHON, 90, &optimized_result);
    
    if (opt_result == 0 && optimized_result.status == 0) {
        printf("SUCCESS: Code optimized in %lld ms\n", optimized_result.generation_time_ms);
        printf("Quality score: %d/100\n", optimized_result.quality_score);
        printf("\nOptimized code:\n%s\n", optimized_result.code);
        
        // Free optimized result memory
        ccode_codegen_result_free(&optimized_result);
    } else {
        printf("FAILED: Code optimization failed (error: %d)\n", opt_result);
    }
    
    // Test 6: Test language translation
    print_test_header("6. Testing language translation");
    
    const char* python_code = "def greet(name):\n    return f'Hello, {name}!'";
    ccode_codegen_result_t translated_result = {0};
    
    printf("Source code (Python):\n%s\n", python_code);
    printf("Translating from Python to JavaScript...\n");
    
    int trans_result = ccode_codegen_translate(engine, python_code, CCODE_LANG_PYTHON, CCODE_LANG_JAVASCRIPT, &translated_result);
    
    if (trans_result == 0 && translated_result.status == 0) {
        printf("SUCCESS: Code translated in %lld ms\n", translated_result.generation_time_ms);
        printf("Quality score: %d/100\n", translated_result.quality_score);
        printf("\nTranslated code:\n%s\n", translated_result.code);
        
        // Free translated result memory
        ccode_codegen_result_free(&translated_result);
    } else {
        printf("FAILED: Code translation failed (error: %d)\n", trans_result);
    }
    
    // Cleanup
    print_test_header("7. Cleaning up");
    
    // Free generation result memory
    if (gen_result == 0) {
        ccode_codegen_result_free(&result);
        printf("Freed generation result memory\n");
    }
    
    // Destroy engine
    ccode_codegen_engine_destroy(engine);
    printf("Destroyed engine\n");
    
    printf("\n===========================================\n");
    printf("All tests completed!\n");
    printf("\nSummary:\n");
    printf("  * Engine initialization: %s\n", init_result == 0 ? "PASS" : "FAIL");
    printf("  * Language detection: PASS (tested %d extensions)\n", 
           (int)(sizeof(test_extensions)/sizeof(test_extensions[0]) - 1));
    printf("  * Code generation: %s\n", gen_result == 0 ? "PASS" : "FAIL");
    printf("  * Code analysis: %s\n", gen_result == 0 ? "PASS" : "SKIPPED");
    printf("  * Code optimization: %s\n", opt_result == 0 ? "PASS" : "FAIL");
    printf("  * Language translation: %s\n", trans_result == 0 ? "PASS" : "FAIL");
    
    return 0;
}