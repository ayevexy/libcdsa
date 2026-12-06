#ifndef LIBCDSA_IPC_H
#define LIBCDSA_IPC_H

#ifdef __linux__

/**
 * @file ipc.h
 * @brief Inter-process communication abstractions.
 */

#include "core/types.h"

typedef struct String* String;
typedef struct StringView StringView;
typedef struct FileStream FileStream;

/**
 * @brief Represents an anonymous pipe.
 */
typedef struct {
    FileStream* read;
    FileStream* write;
} Pipe;

/**
 * @brief Creates an anonymous pipe.
 *
 * @return a Pipe containing the read and write file streams
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
Pipe pipe_create(void);

/**
 * @brief Reads data from a pipe.
 *
 * @param pipe pipe to read from
 * @param buffer buffer to store the received data
 * @param size maximum number of bytes to read
 *
 * @return number of bytes read
 *
 * @exception NULL_POINTER_ERROR if pipe or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes pipe_read(Pipe* pipe, void* buffer, bytes size);

/**
 * @brief Reads a string line from a pipe.
 *
 * @param pipe pipe to read from
 * @param ... optional buffer size
 *
 * @return the line as a string, or nullptr on EOF or failure
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define pipe_read_line(pipe, ...) pipe_read_line_(pipe, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define pipe_read_line_(pipe, size, ...) pipe_read_line(pipe, (char[size]){}, size)

String (pipe_read_line)(Pipe* pipe, char* buffer, bytes size);

/**
 * @brief Writes data to a pipe.
 *
 * @param pipe pipe to write to
 * @param buffer data to write
 * @param size number of bytes to write
 *
 * @return number of bytes written
 *
 * @exception NULL_POINTER_ERROR if pipe or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes pipe_write(Pipe* pipe, const void* buffer, bytes size);

/**
 * @brief Writes a String to a pipe.
 *
 * @param pipe pipe to write to
 * @param string string to write
 * @param ... optional additional formatting arguments
 *
 * @exception NULL_POINTER_ERROR if pipe or string.data is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define pipe_write_string(pipe, string, ...) pipe_write_string(pipe, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (pipe_write_string)(Pipe* pipe, StringView string, ...);

/**
 * @brief Checks whether both ends of a pipe are open.
 *
 * @param pipe pipe to check
 *
 * @return true if both ends are open, false otherwise
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 */
bool pipe_is_open(Pipe* pipe);

/**
 * @brief Checks whether the read end of a pipe is open.
 *
 * @param pipe pipe to check
 *
 * @return true if the read end is open, false otherwise
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 */
bool pipe_is_read_open(Pipe* pipe);

/**
 * @brief Checks whether the write end of a pipe is open.
 *
 * @param pipe pipe to check
 *
 * @return true if the write end is open, false otherwise
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 */
bool pipe_is_write_open(Pipe* pipe);

/**
 * @brief Closes the read end of a pipe.
 *
 * @param pipe pipe whose read end should be closed
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void pipe_close_read(Pipe* pipe);

/**
 * @brief Closes the write end of a pipe.
 *
 * @param pipe pipe whose write end should be closed
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void pipe_close_write(Pipe* pipe);

/**
 * @brief Closes both ends of a pipe.
 *
 * @param pipe pipe whose descriptors should be closed
 *
 * @exception NULL_POINTER_ERROR if pipe is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void pipe_close(Pipe* pipe);

#endif

#endif