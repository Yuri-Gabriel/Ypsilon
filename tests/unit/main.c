#include <stdio.h>

#include "../decorator_test.h"
#include "./test_utils.h"

int main(void) {
    printf("============== Starting unit tests ==============\n");

    TEST(test_trim);
    TEST(test_trim2);

    printf("============== All tests was executed ==============\n");

    test_summary();

    return 0;
}