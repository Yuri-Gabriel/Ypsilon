#include <stdio.h>
#include <assert.h>
#include <string.h>

#include "../decorator_test.h"
#include "../../src/headers/util/util.h"

void test_trim() {
    char str1[] = " ambos ";
    char str2[] = " left";
    char str3[] = "right ";
    char str4[] = "noting";

    trim(str1);
    trim(str2);
    trim(str3);
    trim(str4);

    ASSERT(strcmp(str1, "ambos") == 0);
    ASSERT(strcmp(str2, "left ") == 0);
    ASSERT(strcmp(str3, "right") == 0);
    ASSERT(strcmp(str4, "noting") == 0);
}

void test_trim2() {
    char str1[] = " ambos ";
    char str2[] = " left";

    trim(str1);
    trim(str2);

    ASSERT(strcmp(str1, "ambos") == 0);
    ASSERT(strcmp(str2, "left") == 0);
}