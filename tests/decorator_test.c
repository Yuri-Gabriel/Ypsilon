#include "decorator_test.h"

TestStats test_stats = {0};

void test_summary() {
    printf("================== Test sumary ==================\n");

    printf("Assertions failed: %d\n", test_stats.assertions_failed);
    printf("Failed: %d\n", test_stats.failed);
    printf("Assertions passed: %d\n", test_stats.assertions_passed);
    printf("Passed: %d\n", test_stats.passed);
    printf("Assertions total: %d\n", test_stats.assertions_total);
    printf("Total: %d\n", test_stats.total);

    printf("=================================================\n");
}