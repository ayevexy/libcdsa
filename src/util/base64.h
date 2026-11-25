#ifndef LIBCDSA_BASE64_H
#define LIBCDSA_BASE64_H

/**
 * @file base64.h
 * @brief Provides Base64 encoding and decoding utilities.
 */

#include "core/types.h"

typedef struct String* String;

#define Array(T) T*

/**
 * @brief Encodes binary data into Base64.
 *
 * @param source the source data
 * @param destination the destination buffer
 * @param capacity the maximum number of bytes to write to destination
 * @param size the size of the source data in bytes
 *
 * @return the number of bytes written to the destination buffer
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if destination does not have enough space to hold all bytes
 *
 * @note The destination buffer must have sufficient capacity to store the
 * encoded data, including any required padding.
 */
bytes base64_encode(const byte* source, byte* destination, bytes capacity, bytes size);

/**
 * @brief Encodes binary data into Base64 string.
 *
 * @param source the source data
 * @param size the size of the source data in bytes
 *
 * @return an allocated string containing the Base64-encoded data
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
String base64_encode_to_string(const byte* source, bytes size);

/**
 * @brief Encodes binary data into Base64 byte array.
 *
 * @param source the source data
 * @param size the size of the source data in bytes
 *
 * @return an allocated byte array containing the Base64-encoded data
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
Array(byte) base64_encode_to_array(const byte* source, bytes size);

/**
 * @brief Decodes Base64 data into binary data.
 *
 * @param source the Base64-encoded data
 * @param destination the destination buffer
 * @param capacity the maximum number of bytes to write to destination
 * @param size the size of the encoded data in bytes
 *
 * @return the number of bytes written to the destination buffer
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if source is not in valid Base64 encoding
 *                                   or destination does not have enough space to hold all bytes
 *
 * @note The destination buffer must have sufficient capacity to store the
 * decoded data.
 */
bytes base64_decode(const byte* source, byte* destination, bytes capacity, bytes size);

/**
 * @brief Decodes Base64 data into a string.
 *
 * @param source the source data
 * @param size the size of the source data in bytes
 *
 * @return an allocated string containing the Base64-decoded data
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if source is not in valid Base64 encoding
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
String base64_decode_to_string(const byte* source, bytes size);

/**
 * @brief Decodes Base64 data into a byte array.
 *
 * @param source the source data
 * @param size the size of the source data in bytes
 *
 * @return an allocated byte array containing the Base64-decoded data
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if source is not in valid Base64 encoding
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
Array(byte) base64_decode_to_array(const byte* source, bytes size);

#endif