#include "core/string.h"

#include "core/errors.h"
#include "core/memory.h"
#include "core/array.h"

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

thread_local Allocator* string_memory_allocator = &global_memory_allocator;

static constexpr int NULL_TERMINATOR = 1;

struct String {
    int length;
    uint64 hash;
    bool has_hash;
    const char* data;
    char buffer[];
};

static String string_create(int length) {
    const String string = allocator_alloc(string_memory_allocator, sizeof(struct String) + length + NULL_TERMINATOR);

    if (!string) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for 'new string'");
        return nullptr;
    }

    string->length = length;
    string->has_hash = false;
    string->hash = 0;
    string->data = string->buffer;
    string->buffer[length] = '\0';

    return string;
}

String (string_new)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    const String new_string = string_create(string.length);

    if (!new_string) return nullptr;

    memory_copy(string.data, new_string->buffer, string.length);

    return new_string;
}

String (string_ref)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    const String new_string = string_create(0);

    if (!new_string) return nullptr;

    new_string->data = string.data;
    new_string->length = string.length;

    return new_string;
}

StringView string_view_from_string(String string) {
    return (StringView) {
        .length = string ? string->length : 0,
        .data = string ? string->data : nullptr
    };
}

StringView string_view_from_string_view(StringView string) {
    return string;
}

StringView string_view_from_raw_string(const char* raw_string) {
    return (StringView) {
        .length = raw_string ? strlen(raw_string) : 0,
        .data = raw_string
    };
}

char string_view_ignore_char(char c) {
    return c;
}

StringView string_view_from_nullptr(typeof(nullptr)) {
    return (StringView) { .length = 0, .data = nullptr };
}

void string_destroy(String* string_pointer) {
    if (require_non_null(string_pointer)) return;
    if (require_non_null(*string_pointer)) return;

    String string = *string_pointer;

    allocator_dealloc(string_memory_allocator, string);
    *string_pointer = nullptr;
}

void (string_destroy_all)(void) {
    if (require_non_null(string_memory_allocator)) return;

    allocator_reset(string_memory_allocator);
}

String (string_format)(StringView format, ...) {
    va_list parameters = {};
    va_start(parameters, format);

    String string = string_format_variadic(format, parameters);
    va_end(parameters);

    return string;
}

String (string_format_variadic)(StringView format, va_list parameters) {
    if (require_non_null(format.data)) return nullptr;

    va_list parameters_copy;
    va_copy(parameters_copy, parameters);

    int length = vsnprintf(nullptr, 0, format.data, parameters_copy);
    va_end(parameters_copy);

    if (length < 0) {
        set_error(FORMATTING_ERROR, "failed to format string");
        return nullptr;
    }

    const String string = string_create(length);

    if (!string) return nullptr;

    va_copy(parameters_copy, parameters);
    length = vsnprintf(string->buffer, length + NULL_TERMINATOR, format.data, parameters_copy);
    va_end(parameters_copy);

    if (length < 0) {
        set_error(FORMATTING_ERROR, "failed to format string");
        return nullptr;
    }

    return string;
}

static uint64 djb2_hash(const char* data) {
    uint64 hash = 5381;
    for (int c = *data; c != '\0'; c = *++data) {
        hash = hash * 33 + c;
    }
    return hash;
}

uint64 string_hash_compute(StringView string) {
    if (require_non_null(string.data)) return 0;

    return djb2_hash(string.data);
}

uint64 string_hash_store(String string) {
    if (require_non_null(string)) return 0;

    if (string->has_hash) {
        return string->hash;
    }
    string->hash = djb2_hash(string->data);
    string->has_hash = true;

    return string->hash;
}

char (string_char_at)(StringView string, int index) {
    if (require_non_null(string.data)) return '\0';
    if (index < 0 || index >= string.length) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "index %d out of bounds for length %d", index, string.length);
        return '\0';
    }
    return string.data[index];
}

int (string_length)(StringView string) {
    return string.length;
}

const char* (string_data)(StringView string) {
    return string.data;
}

bool (string_is_empty)(StringView string) {
    if (require_non_null(string.data)) return false;
    return string.length == 0;
}

bool (string_is_blank)(StringView string) {
    if (require_non_null(string.data)) return false;
    for (int i = 0; i < string.length; i++) {
        if (!isspace((uchar) string.data[i]))
            return false;
    }
    return true;
}

int (string_compare)(StringView string, StringView other_string) {
    if (require_non_null(string.data)) return 0;
    if (require_non_null(other_string.data)) return 0;

    if(string.length > other_string.length) return 1;
    if(string.length < other_string.length) return -1;

    return strncmp(string.data, other_string.data, string.length);
}

// custom implementation of POSIX strncasecmp
static int libcdsa_strncasecmp(const char* first, const char* second, uintsize n) {
    for (uintsize i = 0; i < n; i++) {
        const uchar first_char = first[i];
        const uchar second_char = second[i];

        const int difference = tolower(first_char) - tolower(second_char);

        if (difference != 0 || first_char == '\0' || second_char == '\0') {
            return difference;
        }
    }
    return 0;
}

int (string_compare_ignore_case)(StringView string, StringView other_string) {
    if (require_non_null(string.data)) return 0;
    if (require_non_null(other_string.data)) return 0;

    if(string.length > other_string.length) return 1;
    if(string.length < other_string.length) return -1;

    return libcdsa_strncasecmp(string.data, other_string.data, string.length);
}

bool (string_equals)(StringView string, StringView other_string) {
    return (string_compare)(string, other_string) == 0;
}

bool (string_equals_ignore_case)(StringView string, StringView other_string) {
    return (string_compare_ignore_case)(string, other_string) == 0;
}

int (string_index_of_char)(StringView string, char character) {
    if (require_non_null(string.data)) return 0;

    for (int i = 0; i < string.length; i++) {
        if (string.data[i] == character) return i;
    }
    return -1;
}

int (string_last_index_of_char)(StringView string, char character) {
    if (require_non_null(string.data)) return 0;

    for (int i = string.length - 1; i >= 0; i--) {
        if (string.data[i] == character) return i;
    }
    return -1;
}

int (string_index_of_substring)(StringView string, StringView substring) {
    if (require_non_null(string.data)) return 0;
    if (require_non_null(substring.data)) return 0;

    if (substring.length == 0) return 0;
    if (substring.length > string.length) return -1;

    for (int i = 0; i <= string.length - substring.length; i++) {
        if (memcmp(string.data + i, substring.data, (bytes) substring.length) == 0) {
            return i;
        }
    }
    return -1;
}

int (string_last_index_of_substring)(StringView string, StringView substring) {
    if (require_non_null(string.data)) return 0;
    if (require_non_null(substring.data)) return 0;

    if (substring.length == 0) return 0;
    if (substring.length > string.length) return -1;

    for (int i = string.length - substring.length; i >= 0; i--) {
        if (memcmp(string.data + i, substring.data, (bytes) substring.length) == 0) {
            return i;
        }
    }
    return -1;
}

bool (string_contains)(StringView string, StringView substring) {
    return string_index_of_substring(string, substring) >= 0;
}

bool (string_starts_with)(StringView string, StringView prefix) {
    if (require_non_null(string.data)) return false;
    if (require_non_null(prefix.data)) return false;

    return string.length >= prefix.length && memcmp(string.data, prefix.data, (bytes) prefix.length) == 0;
}

bool (string_ends_with)(StringView string, StringView suffix) {
    if (require_non_null(string.data)) return false;
    if (require_non_null(suffix.data)) return false;

    return string.length >= suffix.length
        && memcmp(string.data + string.length - suffix.length, suffix.data, (bytes) suffix.length) == 0;
}

String (string_trim)(StringView string) {
    String half = (string_trim_end)(string);
    String full = string_trim_start(half);
    string_destroy(&half);
    return full;
}

String (string_trim_start)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    int start = 0;
    while (start < string.length && isspace(string.data[start])) {
        start++;
    }
    const int new_length = string.length - start;

    const String new_string = string_create(new_length);

    if (!new_string) return nullptr;

    memory_copy(string.data + start, new_string->buffer, string.length - start);

    return new_string;
}

String (string_trim_end)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    int end = string.length;
    while (end > 0 && isspace(string.data[end - 1])) {
        end--;
    }
    const int new_length = end;

    const String new_string = string_create(new_length);

    if (!new_string) return nullptr;

    memory_copy(string.data, new_string->buffer, end);

    return new_string;
}

String (string_substring)(StringView string, int start, int length) {
    if (require_non_null(string.data)) return nullptr;

    if (start < 0 || length < 0 || start > string.length) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "invalid range start = %d, length = %d", start, length);
        return nullptr;
    }
    const int max_length = string.length - start;
    const int new_length = length > max_length ? max_length : length;

    const String new_string = string_create(new_length);

    if (!new_string) return nullptr;

    memory_copy(string.data + start, new_string->buffer, new_length);

    return new_string;
}

String (string_concat)(StringView string, StringView other_string) {
    if (require_non_null(string.data)) return nullptr;
    if (require_non_null(other_string.data)) return nullptr;

    const int length = string.length + other_string.length;

    const String new_string = string_create(length);

    if (!new_string) return nullptr;

    memory_copy(string.data, new_string->buffer, string.length);
    memory_copy(other_string.data, new_string->buffer + string.length, other_string.length);

    return new_string;
}

String (string_replace_char)(StringView string, char character, char replacement) {
    if (require_non_null(string.data)) return nullptr;

    const String new_string = string_create(string.length);

    if (!new_string) return nullptr;

    for (int i = 0; i < string.length; i++) {
        if (string.data[i] == character) {
            new_string->buffer[i] = replacement;
        } else {
            new_string->buffer[i] = string.data[i];
        }
    }
    return new_string;
}

String (string_replace_substring)(StringView string, StringView target, StringView replacement) {
    if (require_non_null(string.data)) return nullptr;
    if (require_non_null(target.data)) return nullptr;
    if (require_non_null(replacement.data)) return nullptr;

    if (target.length == 0) return nullptr;

    int count = 0;
    for (int i = 0; i <= string.length - target.length; i++) {
        if (memcmp(string.data + i, target.data, target.length) == 0) {
            count++;
            i += target.length - 1;
        }
    }
    const int new_length = string.length + count * (replacement.length - target.length);

    const String new_string = string_create(new_length);

    if (!new_string) return nullptr;

    int input_index = 0;
    int output_index = 0;

    while (input_index < string.length) {
        if (input_index <= string.length - target.length && memcmp(string.data + input_index, target.data, target.length) == 0) {
            memory_copy(replacement.data, new_string->buffer + output_index, replacement.length);
            output_index += replacement.length;
            input_index += target.length;
        } else {
            new_string->buffer[output_index++] = string.data[input_index++];
        }
    }
    return new_string;
}

String (string_repeat)(StringView string, int times) {
    if (require_non_null(string.data)) return nullptr;

    if (times < 0) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "'times' parameter can't be negative");
        return nullptr;
    }
    const int length = string.length * times;

    const String new_string = string_create(length);

    if (!new_string) return nullptr;

    for (int i = 0, offset = 0; i < times; i++) {
        memory_copy(string.data, new_string->buffer + offset, string.length);
        offset += string.length;
    }
    return new_string;
}

String (string_join)(StringView separator, ...) {
    va_list parameters = {};
    va_start(parameters, separator);

    String string = string_join_variadic(separator, parameters);
    va_end(parameters);

    return string;
}

String (string_join_variadic)(StringView separator, va_list parameters) {
    if (require_non_null(separator.data)) return nullptr;

    int total_length = 0;

    va_list parameters_copy;
    va_copy(parameters_copy, parameters);
    while (true) {
        const StringView string = va_arg(parameters_copy, StringView);

        if (!string.data) break;

        total_length += string.length + separator.length;
    }
    total_length -= separator.length;
    va_end(parameters_copy);

    const String new_string = string_create(total_length);

    if (!new_string) return nullptr;

    va_copy(parameters_copy, parameters);
    int offset = 0;
    while (true) {
        const StringView string = va_arg(parameters_copy, StringView);

        if (!string.data) break;

        memory_copy(string.data, new_string->buffer + offset, string.length);

        if (offset + string.length + separator.length < total_length) {
            memory_copy(separator.data, new_string->buffer + offset + string.length, separator.length);
        }
        offset += string.length + separator.length;
    }
    va_end(parameters_copy);

    return new_string;
}

Array(String) (string_split)(StringView string, char delimiter) {
    if (require_non_null(string.data)) return nullptr;
    int count = 1;
    for (int i = 0; i < string.length; i++) {
        if (string.data[i] == delimiter) {
            count++;
        }
    }
    Array(String) strings = array_new(count, String);
    if (!strings) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for 'strings'");
        return nullptr;
    }
    int index = 0;
    for (int i = 0, start = 0; i <= string.length; i++) {
        if (string.data[i] == delimiter || i == string.length) {
            const String new_string = string_create(i - start);

            if (!new_string) return nullptr;

            memory_copy(string.data + start, new_string->buffer, i - start);

            strings[index++] = new_string;
            start = i + 1;
        }
    }
    return strings;
}

Array(String) (string_lines)(StringView string) {
    return (string_split)(string, '\n');
}

String (string_to_uppercase)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    const String new_string = string_create(string.length);

    if (!new_string) return nullptr;

    for (int i = 0; i < string.length; i++) {
        new_string->buffer[i] = toupper(string.data[i]);
    }
    return new_string;
}

String (string_to_lowercase)(StringView string) {
    if (require_non_null(string.data)) return nullptr;

    const String new_string = string_create(string.length);

    if (!new_string) return nullptr;

    for (int i = 0; i < string.length; i++) {
        new_string->buffer[i] = tolower(string.data[i]);
    }
    return new_string;
}

#define DEFINE_STRING_VALUE_OF(T, suffix, format)                                   \
    String string_value_of_##suffix(T value) {                                      \
        const int length = snprintf(nullptr, 0, format, value) + NULL_TERMINATOR;   \
        char data[64];                                                              \
        snprintf(data, length, format, value);                                      \
        return string_new(data);                                                    \
    }

String string_value_of_bool(bool value) {
    return string_ref(value ? "true" : "false");
}

DEFINE_STRING_VALUE_OF(char, char, "%c")

DEFINE_STRING_VALUE_OF(int, int, "%d")

DEFINE_STRING_VALUE_OF(uint, uint, "%u")

DEFINE_STRING_VALUE_OF(long, long, "%ld")

DEFINE_STRING_VALUE_OF(ulong, ulong, "%lu")

DEFINE_STRING_VALUE_OF(llong, llong, "%lld")

DEFINE_STRING_VALUE_OF(ullong, ullong, "%llu")

DEFINE_STRING_VALUE_OF(float, float, "%f")

DEFINE_STRING_VALUE_OF(double, double, "%f")

DEFINE_STRING_VALUE_OF(ldouble, ldouble, "%Lf")

#undef DEFINE_STRING_VALUE_OF

static long parse_long(const char* string, long min, long max) {
    if (require_non_null(string)) return 0;

    errno = 0;
    char *end;
    const long value = strtol(string, &end, 10);

    if (errno == ERANGE || end == string || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string);
        return 0;
    }
    if (value < min || value > max) {
        set_error(NUMBER_FORMAT_ERROR, "number is out of range '%s'", string);
        return 0;
    }
    return value;
}

static ulong parse_ulong(const char* string, ulong max) {
    if (require_non_null(string)) return 0;

    if (string[0] == '-') {
        set_error(NUMBER_FORMAT_ERROR, "number is out of range '%s'", string);
        return 0;
    }

    errno = 0;
    char *end;
    const ulong value = strtoul(string, &end, 10);

    if (errno == ERANGE || end == string || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string);
        return 0;
    }
    if (value > max) {
        set_error(NUMBER_FORMAT_ERROR, "number is out of range '%s'", string);
        return 0;
    }
    return value;
}

short (string_to_short)(StringView string) {
    return parse_long(string.data, SHORT_MIN_VALUE, SHORT_MAX_VALUE);
}

ushort (string_to_ushort)(StringView string) {
    return parse_ulong(string.data, USHORT_MAX_VALUE);
}

int (string_to_int)(StringView string) {
    return parse_long(string.data, INT_MIN_VALUE, INT_MAX_VALUE);
}

uint (string_to_uint)(StringView string) {
    return parse_ulong(string.data, UINT_MAX_VALUE);
}

long (string_to_long)(StringView string) {
    return parse_long(string.data, LONG_MIN_VALUE, LONG_MAX_VALUE);
}

ulong (string_to_ulong)(StringView string) {
    return parse_ulong(string.data, ULONG_MAX_VALUE);
}

llong (string_to_llong)(StringView string) {
    if (require_non_null(string.data)) return 0;

    errno = 0;
    char *end;
    const llong value = strtoll(string.data, &end, 10);

    if (errno == ERANGE || end == string.data || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string.data);
        return 0;
    }
    return value;
}

ullong (string_to_ullong)(StringView string) {
    if (require_non_null(string.data)) return 0;

    if (string.data[0] == '-') {
        set_error(NUMBER_FORMAT_ERROR, "number is out of range '%s'", string.data);
        return 0;
    }

    errno = 0;
    char *end;
    const ullong value = strtoull(string.data, &end, 10);

    if (errno == ERANGE || end == string.data || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string.data);
        return 0;
    }
    return value;
}

float (string_to_float)(StringView string) {
    if (require_non_null(string.data)) return 0;

    errno = 0;
    char *end;
    const float value = strtof(string.data, &end);

    if (errno == ERANGE || end == string.data || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string.data);
        return 0.0f;
    }
    return value;
}

double (string_to_double)(StringView string) {
    if (require_non_null(string.data)) return 0;

    errno = 0;
    char *end;
    const double value = strtod(string.data, &end);

    if (errno == ERANGE || end == string.data || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string.data);
        return 0.0;
    }
    return value;
}

ldouble (string_to_ldouble)(StringView string) {
    if (require_non_null(string.data)) return 0;

    errno = 0;
    char *end;
    const ldouble value = strtold(string.data, &end);

    if (errno == ERANGE || end == string.data || *end != '\0') {
        set_error(NUMBER_FORMAT_ERROR, "invalid number format '%s'", string.data);
        return 0.0L;
    }
    return value;
}

bool (string_to_bool)(StringView string) {
    if (require_non_null(string.data)) return false;

    if (string_equals_ignore_case(string, "true")) {
        return true;
    }
    return false;
}

/* --------------------------------------------------------------------------------- */

static constexpr int MIN_CAPACITY = 10;
static constexpr int MAX_CAPACITY = 1'073'741'824;
static constexpr int GROWN_FACTOR = 2;

struct StringBuilder {
    char* buffer;
    int length;
    int capacity;
};

StringBuilder* (string_builder_new)(bytes capacity) {
    if (capacity < MIN_CAPACITY) capacity = MIN_CAPACITY;

    StringBuilder* builder = memory_try_alloc(sizeof(StringBuilder));
    if (!builder) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to initialize 'string builder'");
        return nullptr;
    }

    char* buffer = memory_try_alloc(capacity * sizeof(char) + NULL_TERMINATOR);
    if (!buffer) {
        memory_dealloc(builder);
        set_error(MEMORY_ALLOCATION_ERROR, "failed to initialize 'string builder' buffer");
        return nullptr;
    }
    buffer[0] = '\0';
    builder->buffer = buffer;
    builder->length = 0;
    builder->capacity = capacity;
    return builder;
}

StringBuilder* (string_builder_from)(StringView string) {
    const bytes capacity = string.length > MIN_CAPACITY ? string.length : MIN_CAPACITY;

    StringBuilder* builder = memory_try_alloc(sizeof(StringBuilder));
    if (!builder) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to initialize 'string builder'");
        return nullptr;
    }

    char* buffer = memory_try_alloc(capacity * sizeof(char) + NULL_TERMINATOR);
    if (!buffer) {
        memory_dealloc(builder);
        set_error(MEMORY_ALLOCATION_ERROR, "failed to initialize 'string builder' buffer");
        return nullptr;
    }
    memory_copy(string.data, buffer, string.length);
    buffer[string.length] = '\0';

    builder->buffer = buffer;
    builder->length = 0;
    builder->capacity = capacity;
    return builder;
}

static bool ensure_capacity(StringBuilder* builder, int capacity) {
    if (capacity < builder->capacity) return true;

    int new_capacity = builder->capacity;
    while (new_capacity <= capacity) {
        if (GROWN_FACTOR > MAX_CAPACITY / new_capacity) {
            return false;
        }
        new_capacity *= GROWN_FACTOR;
    }
    char* new_buffer = memory_try_realloc(builder->buffer, new_capacity + NULL_TERMINATOR);
    if (!new_buffer) {
        return false;
    }
    builder->buffer = new_buffer;
    builder->capacity = new_capacity;
    return true;
}

void string_builder_append_char(StringBuilder* builder, char character) {
    if (require_non_null(builder)) return;

    if (!ensure_capacity(builder, builder->length + 1)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to resize 'string builder' buffer");
        return;
    }
    builder->buffer[builder->length++] = character;
    builder->buffer[builder->length] = '\0';
}

void string_builder_append_string(StringBuilder* builder, StringView string) {
    if (require_non_null(builder)) return;

    if (!ensure_capacity(builder, builder->length + string.length)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to resize 'string builder' buffer");
        return;
    }
    memory_copy(string.data, builder->buffer + builder->length, string.length);

    builder->length += string.length;
    builder->buffer[builder->length] = '\0';
}

#define DEFINE_STRING_BUILDER_APPEND(T, suffix, format)                             \
    void string_builder_append_##suffix(StringBuilder* builder, T value) {          \
        const int length = snprintf(nullptr, 0, format, value) + NULL_TERMINATOR;   \
        char data[64];                                                              \
        snprintf(data, length, format, value);                                      \
        string_builder_append(builder, data);                                       \
    }

DEFINE_STRING_BUILDER_APPEND(int, int, "%d")
DEFINE_STRING_BUILDER_APPEND(uint, uint, "%u")

DEFINE_STRING_BUILDER_APPEND(long, long, "%ld")
DEFINE_STRING_BUILDER_APPEND(ulong, ulong, "%lu")

DEFINE_STRING_BUILDER_APPEND(llong, llong, "%lld")
DEFINE_STRING_BUILDER_APPEND(ullong, ullong, "%llu")

DEFINE_STRING_BUILDER_APPEND(float, float, "%f")
DEFINE_STRING_BUILDER_APPEND(double, double, "%f")
DEFINE_STRING_BUILDER_APPEND(ldouble, ldouble, "%Lf")

void string_builder_insert_char(StringBuilder* builder, int index, char character) {
    if (require_non_null(builder)) return;

    if (index < 0 || index > builder->length) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "index %d out of bounds for length %d", index, builder->length);
        return;
    }
    if (!ensure_capacity(builder, builder->length + 1)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to resize 'string builder' buffer");
        return;
    }
    memory_move(builder->buffer + index, builder->buffer + index + 1, builder->length - index);
    builder->buffer[index] = character;

    builder->length += 1;
    builder->buffer[builder->length] = '\0';
}

void string_builder_insert_string(StringBuilder* builder, int index, StringView string) {
    if (require_non_null(builder)) return;

    if (index < 0 || index > builder->length) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "index %d out of bounds for length %d", index, builder->length);
        return;
    }
    if (!ensure_capacity(builder, builder->length + string.length)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to resize 'string builder' buffer");
        return;
    }
    memory_move(builder->buffer + index, builder->buffer + index + string.length, builder->length - index);
    memory_move(string.data, builder->buffer + index, string.length);

    builder->length += string.length;
    builder->buffer[builder->length] = '\0';
}

#define DEFINE_STRING_BUILDER_INSERT(T, suffix, format)                                 \
    void string_builder_insert_##suffix(StringBuilder* builder, int index, T value) {   \
        const int length = snprintf(nullptr, 0, format, value) + NULL_TERMINATOR;       \
        char data[64];                                                                  \
        snprintf(data, length, format, value);                                          \
        string_builder_insert(builder, index, data);                                    \
    }

DEFINE_STRING_BUILDER_INSERT(int, int, "%d")
DEFINE_STRING_BUILDER_INSERT(uint, uint, "%u")

DEFINE_STRING_BUILDER_INSERT(long, long, "%ld")
DEFINE_STRING_BUILDER_INSERT(ulong, ulong, "%lu")

DEFINE_STRING_BUILDER_INSERT(llong, llong, "%lld")
DEFINE_STRING_BUILDER_INSERT(ullong, ullong, "%llu")

DEFINE_STRING_BUILDER_INSERT(float, float, "%f")
DEFINE_STRING_BUILDER_INSERT(double, double, "%f")
DEFINE_STRING_BUILDER_INSERT(ldouble, ldouble, "%Lf")

void (string_builder_replace)(StringBuilder* builder, int start_index, int end_index, StringView string) {
    if (require_non_null(builder)) return;

    if (start_index < 0 || start_index > builder->length || start_index > end_index) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "invalid range start = %d, end = %d; size = %d", start_index, end_index, builder->length);
        return;
    }

    end_index = end_index > builder->length ? builder->length : end_index;

    const int new_length = builder->length - (end_index - start_index) + string.length;

    if (!ensure_capacity(builder, new_length + 1)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to resize 'string builder' buffer");
        return;
    }

    memory_move(
        builder->buffer + end_index,
        builder->buffer + start_index + string.length,
        builder->length - end_index + 1
    );
    memory_copy(
        string.data,
        builder->buffer + start_index,
        string.length
    );
    builder->length = new_length;
}

void (string_builder_delete)(StringBuilder* builder, int start_index, int end_index) {
    if (require_non_null(builder)) return;

    if (start_index < 0 || end_index > builder->length || start_index > end_index) {
        set_error(INDEX_OUT_OF_BOUNDS_ERROR, "invalid range start = %d, end = %d; size = %d", start_index, end_index, builder->length);
        return;
    }
    memory_move(
        builder->buffer + end_index,
        builder->buffer + start_index,
        builder->length - end_index + NULL_TERMINATOR
    );
    builder->length -= end_index - start_index;
}

void string_builder_ensure_capacity(StringBuilder* builder, int capacity) {
    if (require_non_null(builder)) return;

    if (!ensure_capacity(builder, capacity)) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to expand 'string builder' capacity");
    }
}

int string_builder_length(const StringBuilder* builder) {
    if (require_non_null(builder)) return 0;

    return builder->length;
}

void string_builder_change_length(StringBuilder* builder, int length) {
    if (require_non_null(builder)) return;
    if (require_non_negative(length)) return;

    builder->length = length;
    builder->buffer[length] = '\0';
}

int string_builder_capacity(const StringBuilder* builder) {
    if (require_non_null(builder)) return 0;

    return builder->capacity;
}

bool string_builder_is_empty(const StringBuilder* builder) {
    if (require_non_null(builder)) return false;

    return builder->length == 0;
}

const char* string_builder_data(const StringBuilder* builder) {
    if (require_non_null(builder)) return nullptr;

    return builder->buffer;
}

String string_builder_to_string(const StringBuilder* builder) {
    if (require_non_null(builder)) return nullptr;

    return string_new(builder->buffer);
}

String string_builder_build(StringBuilder* builder) {
    if (require_non_null(builder)) return nullptr;

    String string = string_new(builder->buffer);

    memory_dealloc(builder->buffer);
    memory_dealloc(builder);

    return string;
}

void string_builder_destroy(StringBuilder** builder_pointer) {
    if (require_non_null(builder_pointer)) return;
    if (require_non_null(*builder_pointer)) return;

    StringBuilder* builder = *builder_pointer;

    memory_dealloc(builder->buffer);
    memory_dealloc(builder);

    *builder_pointer = nullptr;
}

bool char_is_letter(char c) {
    return isalpha((uchar) c) != 0;
}

bool char_is_digit(char c) {
    return isdigit((uchar) c) != 0;
}

bool char_is_letter_or_digit(char c) {
    return isalnum((uchar) c) != 0;
}

bool char_is_lowercase(char c) {
    return islower((uchar) c) != 0;
}

bool char_is_uppercase(char c) {
    return isupper((uchar) c) != 0;
}

bool char_is_whitespace(char c) {
    return isspace((uchar) c) != 0;
}

bool char_is_blank(char c) {
    return isblank((uchar) c) != 0;
}

bool char_is_punctuation(char c) {
    return ispunct((uchar) c) != 0;
}

bool char_is_hexadecimal(char c) {
    return isxdigit((uchar) c) != 0;
}

bool char_is_control(char c) {
    return iscntrl((uchar) c) != 0;
}

bool char_is_graphical(char c) {
    return isgraph((uchar) c) != 0;
}

bool char_is_printable(char c) {
    return isprint((uchar) c) != 0;
}

char char_to_lowercase(char c) {
    return tolower((uchar) c);
}

char char_to_uppercase(char c) {
    return toupper((uchar) c);
}
