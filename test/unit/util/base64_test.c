#include "util/base64.h"

#include "core/errors.h"
#include "core/array.h"
#include "core/string.h"

#include <string.h>
#include "unity.h"

#define CAPACITY 64

void setUp(void) {

}

void tearDown(void) {

}

static void test_base64_encode(void) {
    // given
    const char* input = "Hello World!";
    byte output[CAPACITY] = {};
    // when
    bytes written = base64_encode((byte*) input, output, CAPACITY, strlen(input));
    // then
    TEST_ASSERT_EQUAL(16, written);
    TEST_ASSERT_EQUAL_STRING("SGVsbG8gV29ybGQh", output);
}

static void test_base64_encode_to_string(void) {
    // given
    const char* input = "Hello World!";
    // when
    String output = base64_encode_to_string((byte*) input, strlen(input));
    // then
    TEST_ASSERT_EQUAL_STRING("SGVsbG8gV29ybGQh", string_data(output));
    // clean up
    string_destroy(&output);
}

static void test_base64_encode_to_array(void) {
    // given
    const char* input = "Hello World!";
    // when
    Array(byte) output = base64_encode_to_array((byte*) input, strlen(input));
    // then
    TEST_ASSERT_EQUAL_STRING_LEN("SGVsbG8gV29ybGQh", output, 16);
    // clean up
    array_destroy(&output);
}

static void test_base64_decode(void) {
    // given
    const char* input = "SGVsbG8gV29ybGQh";
    byte output[CAPACITY] = {};
    // when
    bytes written = base64_decode((byte*) input, output, CAPACITY, strlen(input));
    // then
    TEST_ASSERT_EQUAL(12, written);
    TEST_ASSERT_EQUAL_STRING("Hello World!", output);
}

static void test_base64_decode_invalid_input(void) {
    // given
    const char* input = "TQ==AAAA";
    byte output[CAPACITY] = {};
    // when
    bytes written; attempt(written = base64_decode((byte*) input, output, CAPACITY, strlen(input)));
    // then
    TEST_ASSERT_EQUAL(0, written);
    TEST_ASSERT_EQUAL_STRING("", output);
}

static void test_base64_decode_to_string(void) {
    // given
    const char* input = "SGVsbG8gV29ybGQh";
    // when
    String output = base64_decode_to_string((byte*) input, strlen(input));
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(output));
    // clean up
    string_destroy(&output);
}

static void test_base64_decode_to_array(void) {
    // given
    const char* input = "SGVsbG8gV29ybGQh";
    // when
    Array(byte) output = base64_decode_to_array((byte*) input, strlen(input));
    // then
    TEST_ASSERT_EQUAL_STRING_LEN("Hello World!", output, 12);
    // clean up
    array_destroy(&output);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_base64_encode);
    RUN_TEST(test_base64_encode_to_string);
    RUN_TEST(test_base64_encode_to_array);
    RUN_TEST(test_base64_decode);
    RUN_TEST(test_base64_decode_invalid_input);
    RUN_TEST(test_base64_decode_to_string);
    RUN_TEST(test_base64_decode_to_array);
    return UNITY_END();
}
