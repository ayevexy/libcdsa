#ifndef LIBCDSA_UUID_H
#define LIBCDSA_UUID_H

/**
 * @file uuid.h
 * @brief UUID generation, parsing, comparison, and conversion.
 */

#include "core/types.h"

typedef struct String* String;
typedef struct StringView StringView;

/**
 * @brief A universally unique identifier (UUID).
 *
 * Stores a 128-bit UUID along with its version and variant.
 */
typedef struct {
    int version;
    int variant;
    union {
        byte data[16];
        struct {
            uint64 most_sig_bits;
            uint64 least_sig_bits;
        };
    };
} UUID;

#ifdef __linux__

/**
 * @brief Generates a random version 4 UUID.
 *
 * @return A randomly generated UUID
 *
 * @exception INPUT_OUTPUT_ERROR If random number generation fails
 */
UUID uuid_random(void);

#endif

/**
 * @brief Creates a UUID from its 128-bit representation.
 *
 * @param most_sig_bits the most significant 64 bits
 * @param least_sig_bits the least significant 64 bits
 *
 * @return the resulting UUID
 */
UUID uuid_of(uint64 most_sig_bits, uint64 least_sig_bits);

/**
 * @brief Parses a UUID from its string representation.
 *
 * @param string the string containing the UUID
 *
 * @return the parsed UUID
 *
 * @exception NULL_POINTER_ERROR If string.data is null
 * @exception ILLEGAL_ARGUMENT_ERROR If the string is not a valid UUID
 */
#define uuid_parse(string) uuid_parse(string_view(string))

UUID (uuid_parse)(StringView string);

/**
 * @brief Computes the hash code of a UUID.
 *
 * @param uuid the UUID to hash
 *
 * @return the UUID hash code
 */
uint64 uuid_hash(UUID uuid);

/**
 * @brief Determines whether two UUIDs are equal.
 *
 * @param uuid the first UUID
 * @param other the second UUID
 *
 * @return true if equal, false otherwise
 */
bool uuid_equals(UUID uuid, UUID other);

/**
 * @brief Compares two UUIDs.
 *
 * @param uuid the first UUID
 * @param other the second UUID
 *
 * @return a negative value if the first UUID is smaller, zero if they
 *         are equal, or a positive value if the first UUID is greater
 */
int uuid_compare(UUID uuid, UUID other);

/**
 * @brief Converts a UUID to its canonical string representation.
 *
 * @param uuid the UUID to convert
 *
 * @return a string containing the canonical UUID representation
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
String uuid_to_string(UUID uuid);

#endif
