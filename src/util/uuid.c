#include "util/uuid.h"

#include "core/errors.h"
#include "core/constraints.h"
#include "core/memory.h"
#include "core/string.h"

#ifdef __linux__

#include <errno.h>
#include <sys/random.h>

static bool random_bytes(byte* buffer, bytes size) {
    bytes offset = 0;

    while (offset < size) {
        const intsize result = getrandom(
            buffer + offset,
            size - offset,
            0
        );

        if (result < 0) {
            if (errno == EINTR) continue;
            return false;
        }

        if (result == 0) return false;

        offset += result;
    }

    return true;
}

UUID uuid_random(void) {
    UUID uuid = { .version = 4, .variant = 2 };

    if (!random_bytes(uuid.data, sizeof(uuid.data))) {
        set_error(INPUT_OUTPUT_ERROR, "failed to generate random UUID");
        return (UUID) {};
    }
    uuid.data[6] = (uuid.data[6] & 0x0F) | 0x40; // Version 4
    uuid.data[8] = (uuid.data[8] & 0x3F) | 0x80; // RFC-compatible variant

    return uuid;
}

#endif

UUID uuid_of(uint64 most_sig_bits, uint64 least_sig_bits) {
    return (UUID) {
        .version = (most_sig_bits >> 12) & 0xF,
        .variant = (least_sig_bits >> 62) & 0x3,
        .most_sig_bits = most_sig_bits,
        .least_sig_bits = least_sig_bits
    };
}

static int hex_digit(char character) {
    if (character >= '0' && character <= '9') return character - '0';
    if (character >= 'a' && character <= 'f') return character - 'a' + 10;
    if (character >= 'A' && character <= 'F') return character - 'A' + 10;
    return -1;
}

UUID (uuid_parse)(StringView string) {
    if (require_non_null(string.data)) return (UUID) {};
    UUID uuid = {};

    if (string.length != 36) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid UUID length");
        return uuid;
    }

    for (int i = 0, j = 0; i < 36;) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (string.data[i++] != '-') {
                set_error(ILLEGAL_ARGUMENT_ERROR, "invalid UUID format");
                return uuid;
            }
            continue;
        }

        const char high = string.data[i++];
        const char low = string.data[i++];

        const int high_digit = hex_digit(high);
        const int low_digit = hex_digit(low);

        if (high_digit < 0 || low_digit < 0) {
            set_error(ILLEGAL_ARGUMENT_ERROR, "invalid UUID hexadecimal digit");
            return uuid;
        }

        uuid.data[j++] = (high_digit << 4) | low_digit;
    }

    uuid.version = uuid.data[6] >> 4;
    uuid.variant = uuid.data[8] >> 6;

    return uuid;
}

uint64 uuid_hash(UUID uuid) {
    uint64 hash = uuid.most_sig_bits ^ uuid.least_sig_bits;

    hash ^= hash >> 30;
    hash *= 0xBF58476D1CE4E5B9;
    hash ^= hash >> 27;
    hash *= 0x94D049BB133111EB;
    hash ^= hash >> 31;

    return hash;
}

bool uuid_equals(UUID uuid, UUID other) {
    return uuid_compare(uuid, other) == 0;
}

int uuid_compare(UUID uuid, UUID other) {
    return memory_compare(uuid.data, other.data, sizeof(uuid.data));
}

String uuid_to_string(UUID uuid) {
    static constexpr char HEX[] = "0123456789abcdef";

    char buffer[37];
    int index = 0;

    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            buffer[index++] = '-';
        }
        buffer[index++] = HEX[uuid.data[i] >> 4];
        buffer[index++] = HEX[uuid.data[i] & 0x0F];
    }
    buffer[index] = '\0';

    return string_new(buffer);
}