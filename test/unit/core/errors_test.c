#include "core/errors.h"

#include <stdlib.h>

#include "unity.h"

// Custom error type
static const Error UNKNOWN_ERROR = ERROR("UNKNOWN_ERROR", "the cause could not be determined");

void setUp(void) {

}

void tearDown(void) {

}

static void exit_handler(void) {
    TEST_ASSERT_TRUE(true); // Reached...
    TEST_ABORT();
}

static void test_set_error_aborts_program(void) {
    // given
    atexit(exit_handler);
    // when
    set_error(UNKNOWN_ERROR);
    // then
    TEST_ASSERT_TRUE(false); // Should not be reached...
}

// Example function that sets an error
static int divide(int a, int b) {
    if (b == 0) {
        set_error(ARITHMETIC_ERROR, "Cannot divide by zero: %d / %d", a, b);
        return -1;
    }
    return a / b;
}

static void test_attempt_on_fail_catch_error(void) {
    // given
    int result; Error error = attempt(result = divide(10, 0));
    // then
    TEST_ASSERT_EQUAL(result, -1);
    TEST_ASSERT_EQUAL(error, ARITHMETIC_ERROR);
    TEST_ASSERT_EQUAL_STRING("ARITHMETIC_ERROR: Cannot divide by zero: 10 / 0", error_message());
}

static void test_attempt_on_success_catch_no_error(void) {
    // given
    int result; Error error = attempt(result = divide(10, 2));
    // then
    TEST_ASSERT_EQUAL(result, 5);
    TEST_ASSERT_EQUAL(error, NO_ERROR);
    TEST_ASSERT_EQUAL_STRING("", error_message());
}

// Example function that handles an error internally and wraps it
static int arithmetic_mean(int values[], int count) {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        sum += values[i];
    }
    int result; Error error;
    if ((error = attempt(result = divide(sum, count)))) {
        // Additional context
        set_error(error, "Arithmetic Mean can't be calculated with zero values");
    }
    return result;
}

static void test_nested_attempt_on_fail_catch_error(void) {
    // given
    int result; Error error = attempt(result = arithmetic_mean((int[]){1}, 0));
    // then
    TEST_ASSERT_EQUAL(result, -1);
    TEST_ASSERT_EQUAL(error, ARITHMETIC_ERROR);
    TEST_ASSERT_EQUAL_STRING("ARITHMETIC_ERROR: Arithmetic Mean can't be calculated with zero values", error_message());
}

static void test_nested_attempt_on_success_catch_no_error(void) {
    // given
    int result; Error error = attempt(result = arithmetic_mean((int[]){5, 5}, 2));
    // then
    TEST_ASSERT_EQUAL(result, 5);
    TEST_ASSERT_EQUAL(error, NO_ERROR);
    TEST_ASSERT_EQUAL_STRING("", error_message());
}

static void test_get_error(void) {
    // given
    attempt(divide(10, 0));
    // then
    TEST_ASSERT_EQUAL(ARITHMETIC_ERROR, error_get());
}

static void test_get_error_message(void) {
    // given
    attempt(divide(10, 0));
    // then
    TEST_ASSERT_EQUAL_STRING("ARITHMETIC_ERROR: Cannot divide by zero: 10 / 0", error_message());
}

static void test_get_error_description(void) {
    // given
    attempt(divide(10, 0));
    // then
    TEST_ASSERT_EQUAL_STRING("Cannot divide by zero: 10 / 0", error_description());
}

static bool handler(void) {
    // then
    TEST_ASSERT_EQUAL(UNKNOWN_ERROR, error_get());
    // and
    return false;
}

static void test_custom_error_handler(void) {
    // given
    uncaught_error_handler = handler;
    // when
    set_error(UNKNOWN_ERROR);
    // clean up
    uncaught_error_handler = nullptr;
}

static void test_require_non_null(void) {
    // then
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_non_null(&(int){0})));
    TEST_ASSERT_EQUAL(NULL_POINTER_ERROR, attempt(require_non_null(nullptr)));
}

static void test_require_positive(void) {
    // then
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_positive(1)));
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, attempt(require_positive(0)));
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, attempt(require_positive(-1)));
}

static void test_require_non_negative(void) {
    // then
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_non_negative(1)));
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_non_negative(0)));
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, attempt(require_non_negative(-1)));
}

static void test_require_in_range(void) {
    // then
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_in_range(0, 0, 2)));
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_in_range(1, 0, 2)));
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_in_range(2, 0, 2)));
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, attempt(require_in_range(-1, 0, 2)));
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, attempt(require_in_range(3, 0, 2)));
}

static void test_require_in_bounds(void) {
    // then
    TEST_ASSERT_EQUAL(NO_ERROR, attempt((void) require_in_bounds(0, 1)));
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, attempt(require_in_bounds(-1, 1)));
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, attempt(require_in_bounds(1, 1)));
}

int main(void) {
    UNITY_BEGIN();

    if (TEST_PROTECT()) RUN_TEST(test_set_error_aborts_program);
    RUN_TEST(test_attempt_on_fail_catch_error);
    RUN_TEST(test_attempt_on_success_catch_no_error);
    RUN_TEST(test_nested_attempt_on_fail_catch_error);
    RUN_TEST(test_nested_attempt_on_success_catch_no_error);
    RUN_TEST(test_get_error);
    RUN_TEST(test_get_error_message);
    RUN_TEST(test_get_error_description);
    RUN_TEST(test_custom_error_handler);

    RUN_TEST(test_require_non_null);
    RUN_TEST(test_require_positive);
    RUN_TEST(test_require_non_negative);
    RUN_TEST(test_require_in_range);
    RUN_TEST(test_require_in_bounds);

    return UNITY_END();
}