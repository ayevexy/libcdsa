#include "core/string.h"

#include "core/errors.h"
#include "core/array.h"

#include <string.h>

#include "unity.h"

void setUp(void) {

}

void tearDown(void) {

}

static void test_create_new_string(void) {
    // given
    const char* raw_string = "Hello World!";
    // when
    String string = string_new(raw_string);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(string));
    TEST_ASSERT_EQUAL(strlen(raw_string), string_length(string));
    // clean up
    string_destroy(&string);
}

static void test_create_reference_string(void) {
    // given
    const char* raw_string = "Hello World!";
    // when
    String string = string_ref(raw_string);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(string));
    TEST_ASSERT_EQUAL(strlen(raw_string), string_length(string));
    // clean up
    string_destroy(&string);
}

static void test_create_string_view(void) {
    // given
    String string = string_ref("Hello World!");
    StringView string_view = (StringView) { .data = "Hello World!", .length = 12 };
    const char* c_raw_string = "Hello World!";
    char* raw_string = "Hello World!";
    int n = 1; char c = 1;
    typeof(nullptr) null = nullptr;
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_view(string).data);
    TEST_ASSERT_EQUAL(12, string_view(string).length);
    // and
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_view(string_view).data);
    TEST_ASSERT_EQUAL(12, string_view(string_view).length);
    // and
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_view(c_raw_string).data);
    TEST_ASSERT_EQUAL(12, string_view(c_raw_string).length);
    // and
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_view(raw_string).data);
    TEST_ASSERT_EQUAL(12, string_view(raw_string).length);
    // and
    TEST_ASSERT_EQUAL(1, string_view(n));
    TEST_ASSERT_EQUAL_CHAR(1, string_view(c));
    // and
    TEST_ASSERT_NULL(string_view(null).data);
    TEST_ASSERT_EQUAL(0, string_view(null).length);
    // clean up
    string_destroy(&string);
}

static void test_destroy_string(void) {
    // given
    String string = string_new("Hello World!");
    // when
    string_destroy(&string);
    // then
    TEST_ASSERT_NULL(string);
}

static void test_create_formatted_string(void) {
    // given
    String format = string_ref("H%dllo W%drld!");
    // when
    String string = string_format(format, 3, 0);
    // then
    TEST_ASSERT_EQUAL_STRING("H3llo W0rld!", string_data(string));
    TEST_ASSERT_EQUAL(strlen(string_data(format)) - 2, string_length(string));
    // clean up
    string_destroy_all(&format, &string);
}

static void test_hash_string(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    uint64 hash = string_hash(string);
    uint64 other = string_hash("Hello World!");
    // then
    TEST_ASSERT_EQUAL(-4851993680078561086, hash);
    TEST_ASSERT_EQUAL(-4851993680078561086, other);
    // clean up
    string_destroy(&string);
}

static void test_get_char_at_index_from_string(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    char c = string_char_at(string, 3);
    // then
    TEST_ASSERT_EQUAL('l', c);
    // clean up
    string_destroy(&string);
}

static void get_chat_at_index_out_of_bounds_test_helper(int index) {
    // given
    String string = string_ref("Hello World!");
    // when
    char c; Error error = attempt(c = string_char_at(string, index));
    // then
    TEST_ASSERT_EQUAL('\0', c);
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, error);
    // clean up
    string_destroy(&string);
}

static void test_get_char_from_string_index_above_bounds_fails(void) {
    get_chat_at_index_out_of_bounds_test_helper(235);
}

static void test_get_char_from_string_negative_index_fails(void) {
    get_chat_at_index_out_of_bounds_test_helper(-1);
}

static void test_string_is_empty(void) {
    // given
    String string = string_ref("");
    // when
    bool empty = string_is_empty(string);
    // then
    TEST_ASSERT_TRUE(empty);
    // clean up
    string_destroy(&string);
}

static void test_string_is_not_empty(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    bool empty = string_is_empty(string);
    // then
    TEST_ASSERT_FALSE(empty);
    // clean up
    string_destroy(&string);
}

static void test_string_is_blank(void) {
    // given
    String string = string_ref("    ");
    // when
    bool blank = string_is_blank(string);
    // then
    TEST_ASSERT_TRUE(blank);
    // clean up
    string_destroy(&string);
}

static void test_string_is_not_blank(void) {
    // given
    String string = string_ref("    Hello World!    ");
    // when
    bool blank = string_is_blank(string);
    // then
    TEST_ASSERT_FALSE(blank);
    // clean up
    string_destroy(&string);
}

static void test_compare_strings_with_same_length(void) {
    // given
    String string = string_ref("aaaaa"); // 'a' is greater than 'A' in ASCII
    String other_string = string_ref("AAAAA");
    // when
    int greater = string_compare(string, other_string);
    int equals = string_compare(string, string);
    int lesser = string_compare(other_string, string);
    // then
    TEST_ASSERT(greater > 0);
    TEST_ASSERT(equals == 0);
    TEST_ASSERT(lesser < 0);
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_compare_strings_with_different_lengths(void) {
    // given
    String string = string_ref("aAaAA");
    String other_string = string_ref("AaA");
    // when
    int greater = string_compare(string, other_string);
    int lesser = string_compare(other_string, string);
    // then
    TEST_ASSERT(greater > 0);
    TEST_ASSERT(lesser < 0);
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_compare_strings_with_same_length_ignore_case(void) {
    // given
    String string = string_ref("aAaAa"); // 'a' is greater than 'A' in ASCII
    String other_string = string_ref("AAaAA");
    // when
    int equals = string_compare_ignore_case(string, other_string);
    // then
    TEST_ASSERT(equals == 0);
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_compare_strings_with_different_lengths_ignore_case(void) {
    // given
    String string = string_ref("aAaAA");
    String other_string = string_ref("AaA");
    // when
    int greater = string_compare_ignore_case(string, other_string);
    int lesser = string_compare_ignore_case(other_string, string);
    // then
    TEST_ASSERT(greater > 0);
    TEST_ASSERT(lesser < 0);
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_string_equals(void) {
    // given
    String string = string_ref("Hello World!");
    String other_string = string_ref("HELLO WORLD!");
    // then
    TEST_ASSERT_TRUE(string_equals(string, string));
    TEST_ASSERT_FALSE(string_equals(string, other_string));
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_string_equals_ignore_case(void) {
    // given
    String string = string_ref("Hello World!");
    String other_string = string_ref("HELLO WORLD!");
    // then
    TEST_ASSERT_TRUE(string_equals(string, string));
    TEST_ASSERT_TRUE(string_equals_ignore_case(string, other_string));
    // clean up
    string_destroy_all(&string, &other_string);
}

static void test_string_index_of_char(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    int index = string_index_of(string, 'l');
    int not_found = string_index_of(string, '9');
    // then
    TEST_ASSERT_EQUAL(2, index);
    TEST_ASSERT_EQUAL(-1, not_found);
    // clean up
    string_destroy(&string);
}

static void test_string_last_index_of_char(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    int index = string_last_index_of(string, 'l');
    int not_found = string_last_index_of(string, '9');
    // then
    TEST_ASSERT_EQUAL(9, index);
    TEST_ASSERT_EQUAL(-1, not_found);
    // clean up
    string_destroy(&string);
}

static void test_string_index_of_substring(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    int index = string_index_of(string, "ll");
    int not_found = string_index_of(string, "aaa");
    // then
    TEST_ASSERT_EQUAL(2, index);
    TEST_ASSERT_EQUAL(-1, not_found);
    // clean up
    string_destroy(&string);
}

static void test_string_last_index_of_substring(void) {
    // given
    String string = string_ref("Hello Worlld!");
    // when
    int index = string_last_index_of(string, "ll");
    int not_found = string_last_index_of(string, "aaa");
    // then
    TEST_ASSERT_EQUAL(9, index);
    TEST_ASSERT_EQUAL(-1, not_found);
    // clean up
    string_destroy(&string);
}

static void test_string_contains_substring(void) {
    // given
    String string = string_ref("Hello World!");
    // then
    TEST_ASSERT_TRUE(string_contains(string, "llo Wor"));
    TEST_ASSERT_FALSE(string_contains(string, "Mars"));
    // clean up
    string_destroy(&string);
}

static void test_string_starts_with_prefix(void) {
    // given
    String string = string_ref("Hello World!");
    // then
    TEST_ASSERT_TRUE(string_starts_with(string, "Hello"));
    TEST_ASSERT_FALSE(string_starts_with(string, "World!"));
    // clean up
    string_destroy(&string);
}

static void test_string_ends_with_prefix(void) {
    // given
    String string = string_ref("Hello World!");
    // then
    TEST_ASSERT_TRUE(string_ends_with(string, "World!"));
    TEST_ASSERT_FALSE(string_ends_with(string, "Hello"));
    // clean up
    string_destroy(&string);
}

static void test_string_trim(void) {
    // given
    String string = string_ref("  Hello World!  ");
    // when
    String trimmed = string_trim(string);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(trimmed));
    TEST_ASSERT_EQUAL(strlen("Hello World!"), string_length(trimmed));
    // clean up
    string_destroy_all(&string, &trimmed);
}

static void test_string_trim_start(void) {
    // given
    String string = string_ref("  Hello World!  ");
    // when
    String trimmed = string_trim_start(string);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!  ", string_data(trimmed));
    TEST_ASSERT_EQUAL(strlen("Hello World!  "), string_length(trimmed));
    // clean up
    string_destroy_all(&string, &trimmed);
}

static void test_string_trim_end(void) {
    // given
    String string = string_ref("  Hello World!  ");
    // when
    String trimmed = string_trim_end(string);
    // then
    TEST_ASSERT_EQUAL_STRING("  Hello World!", string_data(trimmed));
    TEST_ASSERT_EQUAL(strlen("  Hello World!"), string_length(trimmed));
    // clean up
    string_destroy_all(&string, &trimmed);
}

static void test_string_substring(void) {
    // given
    String string = string_ref("Hello World!");

    // when
    String substring_a = string_substring(string, 1, 4);
    // then
    TEST_ASSERT_EQUAL_STRING("ello", string_data(substring_a));
    TEST_ASSERT_EQUAL(strlen("ello"), string_length(substring_a));

    // when
    String substring_b = string_substring(string, 1);
    // then
    TEST_ASSERT_EQUAL_STRING("ello World!", string_data(substring_b));
    TEST_ASSERT_EQUAL(strlen("ello World!"), string_length(substring_b));

    // clean up
    string_destroy_all(&string, &substring_a, &substring_b);
}

static void substring_index_out_of_bounds_test_helper(int start, int length) {
    // given
    String string = string_ref("Hello World!");
    // when
    String substring; Error error = attempt(substring = string_substring(string, start, length));
    // then
    TEST_ASSERT_NULL(substring);
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, error);
    // clean up
    string_destroy(&string);
}

static void test_string_substring_length_less_than_zero_fails(void) {
    substring_index_out_of_bounds_test_helper(0, -1);
}

static void test_string_substring_negative_start_index_fails(void) {
    substring_index_out_of_bounds_test_helper(-1, 3);
}

static void test_string_substring_start_index_greater_than_length_fails(void) {
    substring_index_out_of_bounds_test_helper(30, 3);
}

static void test_string_concat(void) {
    // given
    String hello = string_ref("Hello ");
    String world = string_ref("World!");
    // when
    String hello_world = string_concat(hello, world);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(hello_world));
    TEST_ASSERT_EQUAL(string_length(hello) + string_length(world), string_length(hello_world));
    // clean up
    string_destroy_all(&hello, &world, &hello_world);
}

static void test_string_replace_char(void) {
    // given
    String hello = string_ref("Hello World!");
    // when
    String replaced = string_replace(hello, 'o', '0');
    // then
    TEST_ASSERT_EQUAL_STRING("Hell0 W0rld!", string_data(replaced));
    // clean up
    string_destroy_all(&hello, &replaced);
}

static void test_string_replace_substring(void) {
    // given
    String hello = string_ref("Hello Worlld!");
    // when
    String replaced = string_replace(hello, "ll", "123");
    // then
    TEST_ASSERT_EQUAL_STRING("He123o Wor123d!", string_data(replaced));
    TEST_ASSERT_EQUAL(strlen("He123o Wor123d!"), string_length(replaced));
    // clean up
    string_destroy_all(&hello, &replaced);
}

static void test_string_repeat(void) {
    // given
    String hello = string_ref("Hello");
    // when
    String hello_n_times = string_repeat(hello, 3);
    // then
    TEST_ASSERT_EQUAL_STRING("HelloHelloHello", string_data(hello_n_times));
    TEST_ASSERT_EQUAL(strlen("HelloHelloHello"), string_length(hello_n_times));
    // clean up
    string_destroy_all(&hello, &hello_n_times);
}

static void test_string_repeat_fails_if_times_is_negative(void) {
    // given
    String hello = string_ref("Hello");
    // when
    String hello_n_times; Error error = attempt(hello_n_times = string_repeat(hello, -1));
    // then
    TEST_ASSERT_NULL(hello_n_times);
    TEST_ASSERT_EQUAL(ILLEGAL_ARGUMENT_ERROR, error);
    // clean up
    string_destroy(&hello);
}

static void test_string_join(void) {
    // given
    String hello = string_ref("Hello");
    String world = string_ref("World");
    String exclamation = string_ref("!!!");
    // when
    String full_hello_world = string_join(" ", hello, world, exclamation);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World !!!", string_data(full_hello_world));
    TEST_ASSERT_EQUAL(strlen("Hello World !!!"), string_length(full_hello_world));
    // clean up
    string_destroy_all(&hello, &world, &exclamation, &full_hello_world);
}

static void test_string_split(void) {
    // given
    String string = string_ref("Hello World !!!");
    // when
    Array(String) strings = string_split(string, ' ');
    // then
    TEST_ASSERT_EQUAL_STRING("Hello", string_data(strings[0]));
    TEST_ASSERT_EQUAL(strlen("Hello"), string_length(strings[0]));
    // and
    TEST_ASSERT_EQUAL_STRING("World", string_data(strings[1]));
    TEST_ASSERT_EQUAL(strlen("World"), string_length(strings[1]));
    // and
    TEST_ASSERT_EQUAL_STRING("!!!", string_data(strings[2]));
    TEST_ASSERT_EQUAL(strlen("!!!"), string_length(strings[2]));
    // clean up
    string_destroy(&string);
    array_obliterate(&strings, string_destroy);
}

static void test_string_split_single_word(void) {
    // given
    String string = string_ref("Hello");
    // when
    Array(String) strings = string_split(string, ' ');
    // then
    TEST_ASSERT_EQUAL_STRING("Hello", string_data(strings[0]));
    TEST_ASSERT_EQUAL(strlen("Hello"), string_length(strings[0]));
    // clean up
    string_destroy(&string);
    array_obliterate(&strings, string_destroy);
}

static void test_string_split_empty(void) {
    // given
    String string = string_ref("");
    // when
    Array(String) strings = string_split(string, ' ');
    // then
    TEST_ASSERT_EQUAL_STRING_LEN("", string_data(strings[0]), string_length(strings[0]));
    // clean up
    string_destroy(&string);
    array_obliterate(&strings, string_destroy);
}

static void test_string_to_uppercase(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    String uppercase = string_to_uppercase(string);
    // then
    TEST_ASSERT_EQUAL_STRING("HELLO WORLD!", string_data(uppercase));
    // clean up
    string_destroy_all(&string, &uppercase);
}

static void test_string_to_lowercase(void) {
    // given
    String string = string_ref("Hello World!");
    // when
    String lowercase = string_to_lowercase(string);
    // then
    TEST_ASSERT_EQUAL_STRING("hello world!", string_data(lowercase));
    // clean up
    string_destroy_all(&string, &lowercase);
}

#define ASSERT_STRING_VALUE(expected, value) do {               \
    String string = string_value_of(value);                     \
    TEST_ASSERT_EQUAL_STRING(expected, string_data(string));    \
    string_destroy(&string);                                    \
} while (false)

static void test_string_value_of(void) {
    ASSERT_STRING_VALUE("true", true);
    ASSERT_STRING_VALUE("\n", (char) 10);

    ASSERT_STRING_VALUE("10", (short) 10);
    ASSERT_STRING_VALUE("10", (ushort) 10);

    ASSERT_STRING_VALUE("10", (int) 10);
    ASSERT_STRING_VALUE("10", (uint) 10);

    ASSERT_STRING_VALUE("10", (long) 10);
    ASSERT_STRING_VALUE("10", (ulong) 10);

    ASSERT_STRING_VALUE("10", (llong) 10);
    ASSERT_STRING_VALUE("10", (ullong) 10);

    ASSERT_STRING_VALUE("10.000000", (float) 10);
    ASSERT_STRING_VALUE("10.000000", (double) 10);
    ASSERT_STRING_VALUE("10.000000", (ldouble) 10);
}

static void test_string_to_number(void) {
    TEST_ASSERT_EQUAL(-10, string_to_short("-10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_short("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_short("1'000'000")));

    TEST_ASSERT_EQUAL(10, string_to_ushort("10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ushort("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ushort("-10")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ushort("1'000'000")));

    TEST_ASSERT_EQUAL(-10, string_to_int("-10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_int("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_int("1'000'000'000'000")));

    TEST_ASSERT_EQUAL(10, string_to_uint("10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_uint("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_uint("-10")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_uint("1'000'000'000'000")));

    TEST_ASSERT_EQUAL(-10, string_to_long("-10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_long("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_long("1'000'000'000'000'000'000'000")));

    TEST_ASSERT_EQUAL(10, string_to_ulong("10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ulong("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ulong("-10")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ulong("1'000'000'000'000'000'000'000")));

    TEST_ASSERT_EQUAL(-10, string_to_llong("-10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_llong("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_llong("1'000'000'000'000'000'000'000")));

    TEST_ASSERT_EQUAL(10, string_to_ullong("10"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ullong("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ullong("-10")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ullong("1'000'000'000'000'000'000'000")));

    TEST_ASSERT_EQUAL_FLOAT(-10.0f, string_to_float("-10.0"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_float("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_float("1.0e1000")));

    TEST_ASSERT_EQUAL_FLOAT(-10.0, string_to_double("-10.0"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_double("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_double("1.0e10000")));

    TEST_ASSERT_EQUAL_FLOAT(-10.0L, string_to_ldouble("-10.0"));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ldouble("a")));
    TEST_ASSERT_EQUAL(NUMBER_FORMAT_ERROR, attempt(string_to_ldouble("1.0e10000")));

    TEST_ASSERT_TRUE(string_to_bool("true"));
    TEST_ASSERT_TRUE(string_to_bool("True"));
    TEST_ASSERT_FALSE(string_to_bool("false"));
}

/* --------------------------------------------------------------------------------- */

static void test_create_and_destroy_string_builder(void) {
    // when
    StringBuilder* sb_1 = string_builder_new();
    StringBuilder* sb_2 = string_builder_new(64);
    StringBuilder* sb_3 = string_builder_from("Hello World");
    // then
    TEST_ASSERT_NOT_NULL(string_builder_data(sb_1));
    TEST_ASSERT_EQUAL(0, string_builder_length(sb_1));
    TEST_ASSERT_EQUAL(10, string_builder_capacity(sb_1));
    // and
    TEST_ASSERT_NOT_NULL(string_builder_data(sb_2));
    TEST_ASSERT_EQUAL(0, string_builder_length(sb_2));
    TEST_ASSERT_EQUAL(64, string_builder_capacity(sb_2));
    // and
    TEST_ASSERT_EQUAL_STRING("Hello World", string_builder_data(sb_3));
    TEST_ASSERT_EQUAL(0, string_builder_length(sb_3));
    TEST_ASSERT_EQUAL(11, string_builder_capacity(sb_3));
    // cleanup
    string_builder_destroy(&sb_1);
    string_builder_destroy(&sb_2);
    string_builder_destroy(&sb_3);
    TEST_ASSERT_NULL(sb_1);
    TEST_ASSERT_NULL(sb_2);
    TEST_ASSERT_NULL(sb_3);
}

static void test_string_builder_append(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // when
    string_builder_append(sb, "Hel");
    string_builder_append(sb, 'l');
    string_builder_append(sb, 'o');
    // then
    TEST_ASSERT_EQUAL_STRING("Hello", string_builder_data(sb));
    TEST_ASSERT_EQUAL(strlen("Hello"), string_builder_length(sb));
    TEST_ASSERT_EQUAL(10, string_builder_capacity(sb));
    // cleanup
    string_builder_destroy(&sb);
}

static void test_string_builder_append_numbers(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // when
    string_builder_append_number(sb, 30000);
    string_builder_append(sb, ' ');
    string_builder_append_number(sb, 30000U);
    string_builder_append(sb, ' ');
    // and
    string_builder_append_number(sb, 30000L);
    string_builder_append(sb, ' ');
    string_builder_append_number(sb, 30000UL);
    string_builder_append(sb, ' ');
    // and
    string_builder_append_number(sb, 30000LL);
    string_builder_append(sb, ' ');
    string_builder_append_number(sb, 30000ULL);
    string_builder_append(sb, ' ');
    // and
    string_builder_append_number(sb, 3.14F);
    string_builder_append(sb, ' ');
    string_builder_append_number(sb, 3.14);
    string_builder_append(sb, ' ');
    string_builder_append_number(sb, 3.14L);
    // then
    TEST_ASSERT_EQUAL_STRING(
        "30000 30000 30000 30000 30000 30000 3.140000 3.140000 3.140000",
        string_builder_data(sb)
    );
    // cleanup
    string_builder_destroy(&sb);
}

static void test_string_builder_append_exceeding_capacity_resize_it(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // when
    string_builder_append(sb, "Hello");
    string_builder_append(sb, ' ');
    string_builder_append(sb, "World");
    string_builder_append(sb, '!');
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_builder_data(sb));
    TEST_ASSERT_EQUAL(strlen("Hello World!"), string_builder_length(sb));
    TEST_ASSERT_EQUAL(20, string_builder_capacity(sb));
    // cleanup
    string_builder_destroy(&sb);
}

static void test_string_builder_insert(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // and
    string_builder_append(sb, "el");
    string_builder_append(sb, "Wld");
    // when
    string_builder_insert(sb, 0, "H");           // HelWld
    string_builder_insert(sb, 3, "lo");          // HelloWld
    string_builder_insert(sb, 5, ' ');           // Hello Wld
    string_builder_insert(sb, 7, 'o');           // Hello Wold
    string_builder_insert(sb, 8, 'r');           // Hello World
    string_builder_insert(sb, string_builder_length(sb), '!');  // Hello World!
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_builder_data(sb));
    TEST_ASSERT_EQUAL(strlen("Hello World!"), string_builder_length(sb));
    TEST_ASSERT_EQUAL(20, string_builder_capacity(sb));
    // cleanup
    string_builder_destroy(&sb);
}

static void insert_index_out_of_bounds_test_helper(int index) {
    // given
    StringBuilder* sb = string_builder_new();
    // when
    Error error = attempt(string_builder_insert(sb, index, "Hello"));
    // then
    TEST_ASSERT_EQUAL_STRING("", string_builder_data(sb));
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, error);
    // clean up
    string_builder_destroy(&sb);
}

static void test_string_builder_insert_index_above_bounds_fails(void) {
    insert_index_out_of_bounds_test_helper(10);
}

static void test_string_builder_insert_negative_index_fails(void) {
    insert_index_out_of_bounds_test_helper(-1);
}

static void test_string_builder_insert_numbers(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // when
    string_builder_insert_number(sb, 0, 30000);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    string_builder_insert_number(sb, string_builder_length(sb), 30000U);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    // and
    string_builder_insert_number(sb, string_builder_length(sb), 30000L);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    string_builder_insert_number(sb, string_builder_length(sb), 30000UL);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    // and
    string_builder_insert_number(sb, string_builder_length(sb), 30000LL);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    string_builder_insert_number(sb, string_builder_length(sb), 30000ULL);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    // and
    string_builder_insert_number(sb, string_builder_length(sb), 3.14F);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    string_builder_insert_number(sb, string_builder_length(sb), 3.14);
    string_builder_insert(sb, string_builder_length(sb), ' ');
    string_builder_insert_number(sb, string_builder_length(sb), 3.14L);
    // then
    TEST_ASSERT_EQUAL_STRING(
        "30000 30000 30000 30000 30000 30000 3.140000 3.140000 3.140000",
        string_builder_data(sb)
    );
    // cleanup
    string_builder_destroy(&sb);
}

static void test_string_builder_replace(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // and
    string_builder_append(sb, "Hello World!");

    // when: longer replacement
    string_builder_replace(sb, 6, 8, "Everyone");
    // then
    TEST_ASSERT_EQUAL_STRING("Hello Everyonerld!", string_builder_data(sb));

    // when: shorter replacement
    string_builder_replace(sb, 6, 14, "Code");
    // then
    TEST_ASSERT_EQUAL_STRING("Hello Coderld!", string_builder_data(sb));

    // when: equal-length replacement
    string_builder_replace(sb, 6, 10, "Java");
    // then
    TEST_ASSERT_EQUAL_STRING("Hello Javarld!", string_builder_data(sb));

    // when: deletion
    string_builder_replace(sb, 5, string_builder_length(sb), "");
    // then
    TEST_ASSERT_EQUAL_STRING("Hello", string_builder_data(sb));

    // when: insertion (empty range)
    string_builder_replace(sb, 0, 0, "World ");
    // then
    TEST_ASSERT_EQUAL_STRING("World Hello", string_builder_data(sb));

    // cleanup
    string_builder_destroy(&sb);
}

static void test_string_builder_delete(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // and

    string_builder_append(sb, "Hello World!");
    // when
    string_builder_delete(sb, 5, string_builder_length(sb) - 1);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello!", string_builder_data(sb));
    TEST_ASSERT_EQUAL(strlen("Hello!"), string_builder_length(sb));

    // when
    string_builder_delete(sb, 2);
    // then
    TEST_ASSERT_EQUAL_STRING("He", string_builder_data(sb));
    TEST_ASSERT_EQUAL(strlen("He"), string_builder_length(sb));

    // cleanup
    string_builder_destroy(&sb);
}

static void delete_index_out_of_bounds_test_helper(int start_index, int end_index) {
    // given
    StringBuilder* sb = string_builder_new();
    string_builder_append(sb, "Hello World!");
    // when
    Error error = attempt(string_builder_delete(sb, start_index, end_index));
    // then
    TEST_ASSERT_EQUAL(INDEX_OUT_OF_BOUNDS_ERROR, error);
    // clean up
    string_builder_destroy(&sb);
}

static void test_string_builder_delete_end_index_above_bounds_fails(void) {
    delete_index_out_of_bounds_test_helper(0, 30);
}

static void test_string_builder_delete_negative_start_index_fails(void) {
    delete_index_out_of_bounds_test_helper(-1, 3);
}

static void test_string_builder_delete_start_index_greater_than_end_index_fails(void) {
    delete_index_out_of_bounds_test_helper(4, 3);
}

static void test_string_builder_to_string(void) {
    // given
    StringBuilder* sb = string_builder_new();
    // and
    string_builder_append(sb, "Hello ");
    string_builder_append(sb, "World");
    string_builder_append(sb, "!");
    // when
    String string = string_builder_to_string(sb);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(string));
    TEST_ASSERT_EQUAL(strlen("Hello World!"), string_length(string));
    // cleanup
    string_destroy(&string);
    string_builder_destroy(&sb);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_new_string);
    RUN_TEST(test_create_reference_string);
    RUN_TEST(test_create_string_view);
    RUN_TEST(test_destroy_string);
    RUN_TEST(test_create_formatted_string);
    RUN_TEST(test_hash_string);
    RUN_TEST(test_get_char_at_index_from_string);
    RUN_TEST(test_get_char_from_string_index_above_bounds_fails);
    RUN_TEST(test_get_char_from_string_negative_index_fails);
    RUN_TEST(test_string_is_empty);
    RUN_TEST(test_string_is_not_empty);
    RUN_TEST(test_string_is_blank);
    RUN_TEST(test_string_is_not_blank);
    RUN_TEST(test_compare_strings_with_same_length);
    RUN_TEST(test_compare_strings_with_different_lengths);
    RUN_TEST(test_compare_strings_with_same_length_ignore_case);
    RUN_TEST(test_compare_strings_with_different_lengths_ignore_case);
    RUN_TEST(test_string_equals);
    RUN_TEST(test_string_equals_ignore_case);
    RUN_TEST(test_string_index_of_char);
    RUN_TEST(test_string_last_index_of_char);
    RUN_TEST(test_string_index_of_substring);
    RUN_TEST(test_string_last_index_of_substring);
    RUN_TEST(test_string_contains_substring);
    RUN_TEST(test_string_starts_with_prefix);
    RUN_TEST(test_string_ends_with_prefix);
    RUN_TEST(test_string_trim);
    RUN_TEST(test_string_trim_start);
    RUN_TEST(test_string_trim_end);
    RUN_TEST(test_string_substring);
    RUN_TEST(test_string_substring_length_less_than_zero_fails);
    RUN_TEST(test_string_substring_negative_start_index_fails);
    RUN_TEST(test_string_substring_start_index_greater_than_length_fails);
    RUN_TEST(test_string_concat);
    RUN_TEST(test_string_replace_char);
    RUN_TEST(test_string_replace_substring);
    RUN_TEST(test_string_repeat);
    RUN_TEST(test_string_repeat_fails_if_times_is_negative);
    RUN_TEST(test_string_join);
    RUN_TEST(test_string_split);
    RUN_TEST(test_string_split_single_word);
    RUN_TEST(test_string_split_empty);
    RUN_TEST(test_string_to_uppercase);
    RUN_TEST(test_string_to_lowercase);
    RUN_TEST(test_string_value_of);
    RUN_TEST(test_string_to_number);
    /* ---------------------------------------------------- */
    RUN_TEST(test_create_and_destroy_string_builder);
    RUN_TEST(test_string_builder_append);
    RUN_TEST(test_string_builder_append_exceeding_capacity_resize_it);
    RUN_TEST(test_string_builder_append_numbers);
    RUN_TEST(test_string_builder_insert);
    RUN_TEST(test_string_builder_insert_index_above_bounds_fails);
    RUN_TEST(test_string_builder_insert_negative_index_fails);
    RUN_TEST(test_string_builder_insert_numbers);
    RUN_TEST(test_string_builder_replace);
    RUN_TEST(test_string_builder_delete);
    RUN_TEST(test_string_builder_delete_end_index_above_bounds_fails);
    RUN_TEST(test_string_builder_delete_negative_start_index_fails);
    RUN_TEST(test_string_builder_delete_start_index_greater_than_end_index_fails);
    RUN_TEST(test_string_builder_to_string);
    return UNITY_END();
}