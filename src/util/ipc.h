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
typedef StringView PathView;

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

/**
 * @brief Represents a named pipe.
 */
typedef struct {
    FileStream* stream;
} NamedPipe;

/**
 * @brief The named pipe access mode.
 */
typedef enum {
    NAMED_PIPE_READ,
    NAMED_PIPE_WRITE
} NamedPipeMode;

/**
 * @brief Creates a named pipe in the filesystem.
 *
 * @param name the named pipe path
 *
 * @exception INPUT_OUTPUT_ERROR if creating the named pipe fails
 */
#define named_pipe_create(name) named_pipe_create(path_view(name))

void (named_pipe_create)(PathView name);

/**
 * @brief Removes a named pipe from the filesystem.
 *
 * @param name the named pipe path
 *
 * @exception INPUT_OUTPUT_ERROR if removing the named pipe fails
 */
#define named_pipe_destroy(name) named_pipe_destroy(path_view(name))

void (named_pipe_destroy)(PathView name);

/**
 * @brief Opens a named pipe.
 *
 * @param name the named pipe file name
 * @param mode the named pipe access mode
 *
 * @return the opened named pipe
 *
 * @exception NULL_POINTER_ERROR if name is null
 * @exception INVALID_ARGUMENT_ERROR if mode is invalid
 * @exception INPUT_OUTPUT_ERROR if opening the named pipe fails
 *
 * @note Opening the named pipe for reading or writing may block until another
 *       process opens the complementary end.
 */
#define named_pipe_open(name, mode) named_pipe_open(path_view(name), mode)

NamedPipe (named_pipe_open)(PathView name, NamedPipeMode mode);

/**
 * @brief Reads data from a named pipe.
 *
 * @param named_pipe the named pipe to read from
 * @param buffer buffer to store the received data
 * @param size maximum number of bytes to read
 *
 * @return number of bytes read
 *
 * @exception NULL_POINTER_ERROR if named_pipe or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes named_pipe_read(NamedPipe* named_pipe, void* buffer, bytes size);

/**
 * @brief Reads a string line from a named pipe.
 *
 * @param named_pipe the named pipe to read from
 * @param ... optional buffer size
 *
 * @return the line as a string, or nullptr on EOF or failure
 *
 * @exception NULL_POINTER_ERROR if named_pipe is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define named_pipe_read_line(named_pipe, ...) named_pipe_read_line_(named_pipe, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define named_pipe_read_line_(named_pipe, size, ...) named_pipe_read_line(named_pipe, (char[size]){}, size)

String (named_pipe_read_line)(NamedPipe* named_pipe, char* buffer, bytes size);

/**
 * @brief Writes data to a named pipe.
 *
 * @param named_pipe the named pipe to write to
 * @param buffer data to write
 * @param size number of bytes to write
 *
 * @return number of bytes written
 *
 * @exception NULL_POINTER_ERROR if named_pipe or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes named_pipe_write(NamedPipe* named_pipe, const void* buffer, bytes size);

/**
 * @brief Writes a String to a named pipe.
 *
 * @param named_pipe the named pipe to write to
 * @param string string to write
 * @param ... optional additional formatting arguments
 *
 * @return number of characters written
 *
 * @exception NULL_POINTER_ERROR if named_pipe or string.data is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define named_pipe_write_string(named_pipe, string, ...) named_pipe_write_string(named_pipe, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (named_pipe_write_string)(NamedPipe* named_pipe, StringView string, ...);

/**
 * @brief Checks whether a named pipe is open.
 *
 * @param named_pipe the named pipe
 *
 * @return true if open, false otherwise
 *
 * @exception NULL_POINTER_ERROR if named_pipe is null
 */
bool named_pipe_is_open(NamedPipe* named_pipe);

/**
 * @brief Closes a named pipe.
 *
 * @param named_pipe the named pipe
 *
 * @exception NULL_POINTER_ERROR if named_pipe is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void named_pipe_close(NamedPipe* named_pipe);

#endif

#endif