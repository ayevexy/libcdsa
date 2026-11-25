#include "util/base64.h"

#include "core/errors.h"
#include "core/array.h"
#include "core/string.h"

static constexpr char BASE64_ALPHABET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static bytes encoding_size(bytes size) {
    return 4 * ((size + 2) / 3);
}

static bytes decoding_size(bytes size) {
    return 3 * (size / 4);
}

bytes base64_encode(const byte* source, byte* destination, bytes capacity, bytes size) {
    if (!source || !destination) return 0;

    bytes i = 0, j = 0;

    while (i < size) {
        const uint32 a = source[i++];
        const uint32 b = i < size ? source[i++] : 0;
        const uint32 c = i < size ? source[i++] : 0;

        if (j >= capacity) goto failure;
        destination[j++] = BASE64_ALPHABET[a >> 2];

        if (j >= capacity) goto failure;
        destination[j++] = BASE64_ALPHABET[((a & 0x03) << 4) | (b >> 4)];

        if (j >= capacity) goto failure;
        destination[j++] = BASE64_ALPHABET[((b & 0x0F) << 2) | (c >> 6)];

        if (j >= capacity) goto failure;
        destination[j++] = BASE64_ALPHABET[c & 0x3F];
    }

    const bytes remainder = size % 3;

    if (remainder != 0) {
        destination[j - 1] = '=';
        if (remainder == 1) {
            destination[j - 2] = '=';
        }
    }
    return j;

    failure:
        set_error(ILLEGAL_ARGUMENT_ERROR, "destination buffer does not have enough space");
        return j;
}

String base64_encode_to_string(const byte* source, bytes size) {
    StringBuilder* builder;

    if (NO_ERROR != attempt(builder = string_builder_new(encoding_size(size) + 1))) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for result string");
        return nullptr;
    }

    const int length = base64_encode(
        source, (byte*) string_builder_data(builder),
        string_builder_capacity(builder), size
    );
    ((char*) string_builder_data(builder))[length] = '\0';

    return string_builder_build(builder);
}

Array(byte) base64_encode_to_array(const byte* source, bytes size) {
    Array(byte) array;

    if (NO_ERROR != attempt(array = array_new(encoding_size(size), byte))) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for result array");
        return nullptr;
    }
    base64_encode(source, array, array_length(array), size);

    return array;
}

static int base64_decode_value(char character) {
    if (character >= 'A' && character <= 'Z') {
        return character - 'A';
    }
    if (character >= 'a' && character <= 'z') {
        return character - 'a' + 26;
    }
    if (character >= '0' && character <= '9') {
        return character - '0' + 52;
    }
    if (character == '+') {
        return 62;
    }
    if (character == '/') {
        return 63;
    }
    return -1;
}

bytes base64_decode(const byte* source, byte* destination, bytes capacity, bytes size) {
    if (!source || !destination) return 0;

    bytes i = 0, j = 0;

    if (size % 4 != 0) {
        goto scheme_failure;
    }

    while (i < size) {
        const int32 a = base64_decode_value(source[i++]);
        const int32 b = base64_decode_value(source[i++]);

        const int32 c = source[i] == '=' ? 0 : base64_decode_value(source[i]);
        i++;

        const int32 d = source[i] == '=' ? 0 : base64_decode_value(source[i]);
        i++;

        if (a < 0 || b < 0 || c < 0 || d < 0) {
            goto scheme_failure;
        }

        const bool padding_c = source[i - 2] == '=';
        const bool padding_d = source[i - 1] == '=';

        if (padding_c && (!padding_d || i != size)) {
            goto scheme_failure;
        }
        if (padding_d && i != size) {
            goto scheme_failure;
        }
        if (padding_c && (b & 0x0F) != 0) {
            goto scheme_failure;
        }
        if (padding_d && !padding_c && (c & 0x03) != 0) {
            goto scheme_failure;
        }

        if (j >= capacity) goto limit_failure;
        destination[j++] = (byte)((a << 2) | (b >> 4));

        if (source[i - 2] != '=') {
            if (j >= capacity) goto limit_failure;
            destination[j++] = (byte)((b << 4) | (c >> 2));
        }
        if (source[i - 1] != '=') {
            if (j >= capacity) goto limit_failure;
            destination[j++] = (byte)((c << 6) | d);
        }
    }

    return j;

    limit_failure:
        set_error(ILLEGAL_ARGUMENT_ERROR, "destination buffer does not have enough space");
        return j;
    scheme_failure:
        set_error(ILLEGAL_ARGUMENT_ERROR, "source data is not valid Base64");
        return 0;
}

String base64_decode_to_string(const byte* source, bytes size) {
    StringBuilder* builder;

    if (NO_ERROR != attempt(builder = string_builder_new(decoding_size(size) + 1))) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for result string");
        return nullptr;
    }

    int length;
    if (NO_ERROR != attempt(length = base64_decode(source, (byte*) string_builder_data(builder), string_builder_capacity(builder), size))) {
        set_error(error_get(), error_description());
        return nullptr;
    }
    ((char*) string_builder_data(builder))[length] = '\0';

    return string_builder_build(builder);
}

Array(byte) base64_decode_to_array(const byte* source, bytes size) {
    Array(byte) array;

    if (NO_ERROR != attempt(array = array_new(decoding_size(size), byte))) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for result array");
        return nullptr;
    }
    if (NO_ERROR != attempt(base64_decode(source, array, array_length(array), size))) {
        set_error(error_get(), error_description());
        return nullptr;
    }

    return array;
}