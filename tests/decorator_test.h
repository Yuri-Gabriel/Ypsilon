#ifndef DECORATOR_TEST_H
#define DECORATOR_TEST_H

#include <stdio.h>

#define COLOR_RESET  "\033[0m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_GREEN  "\033[32m"
#define COLOR_RED    "\033[31m"

typedef struct {
    int total;
    int passed;
    int failed;
    int assertions_failed;
    int assertions_passed;
    int assertions_total;
} TestStats;

extern TestStats test_stats;

#define ASSERT(expr) do {                                      \
    if (!(expr)) {                                             \
        fprintf(stderr,                                       \
            COLOR_RED "[ASSERT FAIL] %s:%d: %s" COLOR_RESET "\n", \
            __FILE__, __LINE__, #expr);                       \
        test_stats.assertions_failed++;                       \
    } else {                                                   \
        test_stats.assertions_passed++;                        \
    }                                                         \
    test_stats.assertions_total++;                             \
} while (0)

#define TEST(funcao) do {                                      \
    printf(COLOR_YELLOW "[TEST] %s" COLOR_RESET "\n", #funcao); \
    int previous_failures = test_stats.assertions_failed;     \
    test_stats.total++;                                       \
    funcao();                                                 \
    if (test_stats.assertions_failed == previous_failures) {  \
        printf(COLOR_GREEN "[PASS] %s" COLOR_RESET "\n\n", #funcao); \
        test_stats.passed++;                                  \
    } else {                                                  \
        printf(COLOR_RED "[FAIL] %s" COLOR_RESET "\n\n", #funcao); \
        test_stats.failed++;                                  \
    }                                                         \
} while (0)

void test_summary(void);

#endif