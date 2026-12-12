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

/**
 * @brief Represents the current state of a Unix socket.
 */
typedef enum {
    UNIX_SOCKET_IDLE,
    UNIX_SOCKET_BOUND,
    UNIX_SOCKET_LISTENING,
    UNIX_SOCKET_CONNECTED,
    UNIX_SOCKET_CLOSED
} UnixSocketStatus;

/**
 * @brief Represents a Unix Socket.
 */
typedef struct {
    FileStream* stream;
    UnixSocketStatus status;
    bool can_read;
    bool can_write;
} UnixSocket;

/**
 * @brief Creates an unbound Unix socket.
 *
 * @return a newly created Unix socket
 *
 * @exception INPUT_OUTPUT_ERROR if the socket could not be created
 */
UnixSocket unix_socket_create(void);

/**
 * @brief Binds a Unix socket to a filesystem path.
 *
 * @param unix_socket the Unix socket
 * @param path the filesystem path
 *
 * @exception NULL_POINTER_ERROR if unix_socket or path is null
 * @exception ILLEGAL_ARGUMENT_ERROR if path is too long
 * @exception INPUT_OUTPUT_ERROR if the socket could not be bound
 */
#define unix_socket_bind(unix_socket, path) unix_socket_bind(unix_socket, path_view(path))

void (unix_socket_bind)(UnixSocket* unix_socket, PathView path);

/**
 * @brief Marks a bound Unix socket as listening for incoming connections.
 *
 * @param unix_socket the Unix socket
 * @param backlog the maximum number of pending connections (optional)
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if backlog is negative
 * @exception ILLEGAL_STATE_ERROR if the socket is not bound
 * @exception INPUT_OUTPUT_ERROR if the socket could not start listening
 */
#define unix_socket_listen(unix_socket, ...) unix_socket_listen_(unix_socket, __VA_OPT__(__VA_ARGS__,) 0, __VA_ARGS__)

#define unix_socket_listen_(unix_socket, backlog, ...) unix_socket_listen(unix_socket, backlog)

void (unix_socket_listen)(UnixSocket* unix_socket, int backlog);

/**
 * @brief Accepts an incoming connection.
 *
 * Blocks until an incoming connection is accepted.
 *
 * @param unix_socket the listening Unix socket
 *
 * @return a newly connected Unix socket, independent of the listening socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_STATE_ERROR if the socket is not listening
 * @exception INPUT_OUTPUT_ERROR if the connection could not be accepted
 */
UnixSocket unix_socket_accept(UnixSocket* unix_socket);

/**
 * @brief Connects a Unix socket to a listening Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param path the filesystem path of the listening Unix socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket or path is null
 * @exception ILLEGAL_ARGUMENT_ERROR if path is too long
 * @exception ILLEGAL_STATE_ERROR if socket is already connected
 * @exception INPUT_OUTPUT_ERROR if the connection could not be established
 */
#define unix_socket_connect(unix_socket, path) unix_socket_connect(unix_socket, path_view(path))

void (unix_socket_connect)(UnixSocket* unix_socket, PathView path);

/**
 * @brief Reads bytes from a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param buffer the destination buffer
 * @param size the maximum number of bytes to read
 *
 * @return the number of bytes read, or zero if the connection was closed
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if the read operation fails
 *
 * @note The function may read fewer bytes than requested.
 */
bytes unix_socket_read(UnixSocket* unix_socket, void* buffer, bytes size);

/**
 * @brief Reads a line from a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param buffer the destination buffer
 * @param size the buffer capacity
 *
 * @return the received line, or nullptr on EOF
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if the read operation fails
 */
#define unix_socket_read_line(unix_socket, ...) unix_socket_read_line_(unix_socket, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define unix_socket_read_line_(unix_socket, size, ...) unix_socket_read_line(unix_socket, (char[size]){}, size)

String (unix_socket_read_line)(UnixSocket* unix_socket, char* buffer, bytes size);

/**
 * @brief Writes bytes to a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param buffer the source buffer
 * @param size the number of bytes to write
 *
 * @return the number of bytes written
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if the write operation fails
 *
 * @note The function may write fewer bytes than requested.
 */
bytes unix_socket_write(UnixSocket* unix_socket, const void* buffer, bytes size);

/**
 * @brief Writes a string to a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param string the string to write
 * @param ... optional format arguments
 *
 * @return the number of characters written
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception INPUT_OUTPUT_ERROR if the write operation fails
 */
#define unix_socket_write_string(unix_socket, string, ...) unix_socket_write_string(unix_socket, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (unix_socket_write_string)(UnixSocket* unix_socket, StringView string, ...);

/**
 * @brief Specifies the directions to shut down on a Unix socket.
 */
typedef enum {
    UNIX_SOCKET_SHUTDOWN_READ,
    UNIX_SOCKET_SHUTDOWN_WRITE,
    UNIX_SOCKET_SHUTDOWN_READ_WRITE
} UnixSocketShutdownMode;

/**
 * @brief Shuts down one or both directions of a connected Unix socket.
 *
 * Shutting down a direction prevents further communication in that direction
 * without closing the socket.
 *
 * @param unix_socket the Unix socket
 * @param mode the directions to shut down
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid
 * @exception ILLEGAL_STATE_ERROR if the socket is not connected
 * @exception INPUT_OUTPUT_ERROR if the shutdown operation fails
 */
void unix_socket_shutdown(UnixSocket* unix_socket, UnixSocketShutdownMode mode);

/**
 * @brief Closes a Unix socket.
 *
 * @param unix_socket the Unix socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception INPUT_OUTPUT_ERROR if the socket could not be closed
 */
void unix_socket_close(UnixSocket* unix_socket);

/**
 * @brief Removes a Unix socket from the filesystem.
 *
 * @param name the filesystem path of the Unix socket
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if name is invalid
 * @exception INPUT_OUTPUT_ERROR if removing the socket fails
 *
 * @note This does not close any open connections associated with the socket.
 */
#define unix_socket_destroy(name) unix_socket_destroy(path_view(name))

void (unix_socket_destroy)(PathView name);

#endif

#endif