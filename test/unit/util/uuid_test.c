#include "util/uuid.h"

#include "core/string.h"

#include "unity.h"

void setUp(void) {

}

void tearDown(void) {

}

#ifdef __linux__

static void test_uuid_random(void) {
    // when
    UUID uuid = uuid_random();
    // then
    TEST_ASSERT_NOT_EQUAL(0, uuid.most_sig_bits);
    TEST_ASSERT_NOT_EQUAL(0, uuid.least_sig_bits);
}

#endif

static void test_uuid_parse(void) {
    // given
    const char* string = "ce220773-1706-960d-2de1-6edf10942c25";
    // when
    UUID uuid = uuid_parse(string);
    // then
    TEST_ASSERT_EQUAL(978976666783523534, uuid.most_sig_bits);
    TEST_ASSERT_EQUAL(2678678678567575853, uuid.least_sig_bits);
}

static void test_uuid_to_string(void) {
    // given
    const UUID uuid = uuid_of(978976666783523534, 2678678678567575853);
    // when
    String string = uuid_to_string(uuid);
    // then
    TEST_ASSERT_EQUAL_STRING("ce220773-1706-960d-2de1-6edf10942c25", string_data(string));
    // clean up
    string_destroy(&string);
}

int main(void) {
    UNITY_BEGIN();
#ifdef __linux__
    RUN_TEST(test_uuid_random);
#endif
    RUN_TEST(test_uuid_parse);
    RUN_TEST(test_uuid_to_string);
    return UNITY_END();
}