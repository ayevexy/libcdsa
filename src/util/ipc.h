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
 * @brief Reads a line from a pipe.
 *
 * @param pipe pipe to read from
 * @param ... optional buffer size
 *
 * @return the line as a string, or nullptr if the end of the stream is reached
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
 * @exception NULL_POINTER_ERROR if pipe or string is null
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
 * @brief Reads a line from a named pipe.
 *
 * @param named_pipe the named pipe to read from
 * @param ... optional buffer size
 *
 * @return the line as a string, or nullptr if the end of the stream is reached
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
 * @exception NULL_POINTER_ERROR if named_pipe or string is null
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
 * @brief Represents the current state of a socket.
 */
typedef enum {
    SOCKET_IDLE,
    SOCKET_BOUND,
    SOCKET_LISTENING,
    SOCKET_REFUSED,
    SOCKET_PENDING,
    SOCKET_CONNECTED,
    SOCKET_CLOSED
} SocketStatus;

/**
 * @brief Defines whether socket operations block until completion.
 */
typedef enum {
    SOCKET_BLOCKING,
    SOCKET_NONBLOCKING
} SocketMode;

/**
 * @brief Specifies the directions to shut down on a socket.
 */
typedef enum {
    SOCKET_SHUTDOWN_READ,
    SOCKET_SHUTDOWN_WRITE,
    SOCKET_SHUTDOWN_READ_WRITE
} SocketShutdownMode;

/**
 * @brief Configuration options for a socket.
 */
typedef struct {
    bool reuse_address;
    bool reuse_port;
    bool keep_alive;
    bool broadcast;
    bytes receive_buffer;
    bytes send_buffer;
    uint receive_timeout;
    uint send_timeout;
    bool tcp_no_delay;
} SocketOptions;

/**
 * @brief Represents a Socket.
 */
typedef struct {
    FileStream* stream;
    SocketStatus status;
    SocketMode mode;
    SocketOptions options;
    bool can_read;
    bool can_write;
} Socket;

/**
 * @brief Represents a Unix Socket.
 */
typedef Socket UnixSocket;

/**
 * @brief Represents a Network Socket.
 */
typedef Socket NetworkSocket;

/**
 * @brief Creates an idle Unix socket.
 *
 * @return a newly created Unix socket
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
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
 * @exception ILLEGAL_STATE_ERROR if unix_socket is not idle
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->status == SOCKET_BOUND if binding was successful.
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
 * @exception ILLEGAL_STATE_ERROR if unix_socket is not bound
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->status == SOCKET_LISTENING if listening was successful.
 */
#define unix_socket_listen(unix_socket, ...) unix_socket_listen_(unix_socket, __VA_OPT__(__VA_ARGS__,) 0, __VA_ARGS__)

#define unix_socket_listen_(unix_socket, backlog, ...) unix_socket_listen(unix_socket, backlog)

void (unix_socket_listen)(UnixSocket* unix_socket, int backlog);

/**
 * @brief Accepts an incoming connection.
 *
 * @param unix_socket the listening Unix socket
 *
 * @return a newly connected Unix socket, independent of the listening socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_STATE_ERROR if unix_socket is not listening
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The returned socket uses the same blocking mode as the listening socket.
 */
UnixSocket unix_socket_accept(UnixSocket* unix_socket);

/**
 * @brief Connects a Unix socket to a listening Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param path the filesystem path of the listening Unix socket
 *
 * @return true if the connection was established, false if connection is still pending (non-blocking mode)
 *
 * @exception NULL_POINTER_ERROR if unix_socket or path is null
 * @exception ILLEGAL_ARGUMENT_ERROR if path is too long
 * @exception ILLEGAL_STATE_ERROR if unix_socket is not idle
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->status == SOCKET_CONNECTED if the connection was successfully established.
 * @post unix_socket->status == SOCKET_PENDING if the connection is still being established (non-blocking mode).
 * @post unix_socket->status == SOCKET_REFUSED if the connection could not be initiated.
 */
#define unix_socket_connect(unix_socket, path) unix_socket_connect(unix_socket, path_view(path))

bool (unix_socket_connect)(UnixSocket* unix_socket, PathView path);

/**
 * @brief Sets the blocking mode of a Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param mode the desired socket mode
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid
 * @exception ILLEGAL_STATE_ERROR if unix_socket is closed
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void unix_socket_set_mode(UnixSocket* unix_socket, SocketMode mode);

/**
 * @brief Applies the configured options to a Unix socket.
 *
 * @param unix_socket the Unix socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void unix_socket_apply_options(UnixSocket* unix_socket);

/**
 * @brief Checks whether a connection has been established.
 *
 * @param unix_socket the Unix socket
 *
 * @return true if the connection was established, false if connection is still pending (non-blocking mode)
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception ILLEGAL_STATE_ERROR if unix_socket is not pending
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->status == SOCKET_CONNECTED if the connection was successfully established.
 * @post unix_socket->status == SOCKET_PENDING if the connection is still being established.
 * @post unix_socket->status == SOCKET_REFUSED if the connection could not be established.
 */
bool unix_socket_check_connection(UnixSocket* unix_socket);

/**
 * @brief Reads bytes from a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param buffer the destination buffer
 * @param size the maximum number of bytes to read
 *
 * @return the number of bytes read, 0 if end-of-stream is reached, or -1 if the operation would block
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The function may read fewer bytes than requested.
 */
intsize unix_socket_read(UnixSocket* unix_socket, void* buffer, bytes size);

/**
 * @brief Reads a line from a connected Unix socket.
 *
 * @param unix_socket the Unix socket
 * @param buffer the destination buffer
 * @param size the buffer capacity
 *
 * @return the received line, or nullptr if the end of the stream is reached
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception UNSUPPORTED_OPERATION_ERROR if unix_socket is non-blocking
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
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
 * @return the number of bytes written, 0 if end-of-stream is reached, or -1 if the operation would block
 *
 * @exception NULL_POINTER_ERROR if unix_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The function may write fewer bytes than requested.
 */
intsize unix_socket_write(UnixSocket* unix_socket, const void* buffer, bytes size);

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
 * @exception UNSUPPORTED_OPERATION_ERROR if unix_socket is non-blocking
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define unix_socket_write_string(unix_socket, string, ...) unix_socket_write_string(unix_socket, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (unix_socket_write_string)(UnixSocket* unix_socket, StringView string, ...);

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
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->can_read == false if mode is SOCKET_SHUTDOWN_READ or SOCKET_SHUTDOWN_READ_WRITE.
 * @post unix_socket->can_write == false if mode is SOCKET_SHUTDOWN_WRITE or SOCKET_SHUTDOWN_READ_WRITE.
 */
void unix_socket_shutdown(UnixSocket* unix_socket, SocketShutdownMode mode);

/**
 * @brief Closes a Unix socket.
 *
 * @param unix_socket the Unix socket
 *
 * @exception NULL_POINTER_ERROR if unix_socket is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post unix_socket->status == SOCKET_CLOSED if closing was successful.
 */
void unix_socket_close(UnixSocket* unix_socket);

/**
 * @brief Creates an idle network socket.
 *
 * @return a newly created network socket
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
NetworkSocket network_socket_create(void);

/**
 * @brief Binds a network socket to a local network address.
 *
 * @param network_socket the network socket
 * @param host the local IP address
 * @param port the local port
 *
 * @exception NULL_POINTER_ERROR if network_socket or host is null
 * @exception ILLEGAL_STATE_ERROR if network_socket is not idle
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->status == SOCKET_BOUND if binding was successful.
 */
#define network_socket_bind(network_socket, address, port)  network_socket_bind(network_socket, string_view(address), port)

void (network_socket_bind)(NetworkSocket* network_socket, StringView host, uint16 port);

/**
 * @brief Marks a bound network socket as listening for incoming connections.
 *
 * @param network_socket the network socket
 * @param backlog the maximum number of pending connections (optional)
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if backlog is negative
 * @exception ILLEGAL_STATE_ERROR if network_socket is not bound
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->status == SOCKET_LISTENING if listening was successful.
 */
#define network_socket_listen(network_socket, ...) network_socket_listen_(network_socket, __VA_OPT__(__VA_ARGS__,) 0, __VA_ARGS__)

#define network_socket_listen_(network_socket, backlog, ...) network_socket_listen(network_socket, backlog)

void (network_socket_listen)(NetworkSocket* network_socket, int backlog);

/**
 * @brief Accepts an incoming connection.
 *
 * @param network_socket the listening network socket
 *
 * @return a newly connected network socket, independent of the listening socket
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception ILLEGAL_STATE_ERROR if network_socket is not listening
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The returned socket uses the same blocking mode as the listening socket.
 */
NetworkSocket network_socket_accept(NetworkSocket* network_socket);

/**
 * @brief Connects a network socket to a remote network address.
 *
 * @param network_socket the network socket
 * @param host the remote IP address
 * @param port the remote port
 *
 * @return true if the connection was established, false if connection is still pending (non-blocking mode)
 *
 * @exception NULL_POINTER_ERROR if network_socket or host is null
 * @exception ILLEGAL_ARGUMENT_ERROR if host  is too long
 * @exception ILLEGAL_STATE_ERROR if network_socket is not idle
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->status == SOCKET_CONNECTED if the connection was successfully established.
 * @post network_socket->status == SOCKET_PENDING if the connection is still being established (non-blocking mode).
 * @post network_socket->status == SOCKET_REFUSED if the connection could not be initiated.
 */
#define network_socket_connect(network_socket, address, port) network_socket_connect(network_socket, string_view(address), port)

bool (network_socket_connect)(NetworkSocket* network_socket, StringView host, uint16 port);

/**
 * @brief Sets the blocking mode of a network socket.
 *
 * @param network_socket the network socket
 * @param mode the desired socket mode
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid
 * @exception ILLEGAL_STATE_ERROR if network_socket is closed
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void network_socket_set_mode(NetworkSocket* network_socket, SocketMode mode);

/**
 * @brief Applies the configured options to a network socket.
 *
 * @param network_socket the network socket
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void network_socket_apply_options(NetworkSocket* network_socket);

/**
 * @brief Checks whether a connection has been established.
 *
 * @param network_socket the network socket
 *
 * @return true if the connection was established, false if connection is still pending (non-blocking mode)
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception ILLEGAL_STATE_ERROR if network_socket is not pending
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->status == SOCKET_CONNECTED if the connection was successfully established.
 * @post network_socket->status == SOCKET_PENDING if the connection is still being established.
 * @post network_socket->status == SOCKET_REFUSED if the connection could not be established.
 */
bool network_socket_check_connection(NetworkSocket* network_socket);

/**
 * @brief Reads bytes from a connected network socket.
 *
 * @param network_socket the network socket
 * @param buffer the destination buffer
 * @param size the maximum number of bytes to read
 *
 * @return the number of bytes read, 0 if end-of-stream is reached, or -1 if the operation would block
 *
 * @exception NULL_POINTER_ERROR if network_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The function may read fewer bytes than requested.
 */
intsize network_socket_read(NetworkSocket* network_socket, void* buffer, bytes size);

/**
 * @brief Reads a line from a connected network socket.
 *
 * @param network_socket the network socket
 * @param buffer the destination buffer
 * @param size the buffer capacity
 *
 * @return the received line, or nullptr if the end of the stream is reached
 *
 * @exception NULL_POINTER_ERROR if network_socket or buffer is null
 * @exception UNSUPPORTED_OPERATION_ERROR if network_socket is non-blocking
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define network_socket_read_line(network_socket, ...) network_socket_read_line_(network_socket, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define network_socket_read_line_(network_socket, size, ...) network_socket_read_line(network_socket, (char[size]){}, size)

String (network_socket_read_line)(NetworkSocket* network_socket, char* buffer, bytes size);

/**
 * @brief Writes bytes to a connected network socket.
 *
 * @param network_socket the network socket
 * @param buffer the source buffer
 * @param size the number of bytes to write
 *
 * @return the number of bytes written, 0 if the connection was closed, or -1 if the operation would block
 *
 * @exception NULL_POINTER_ERROR if network_socket or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note The function may write fewer bytes than requested.
 */
intsize network_socket_write(NetworkSocket* network_socket, const void* buffer, bytes size);

/**
 * @brief Writes a string to a connected network socket.
 *
 * @param network_socket the network socket
 * @param string the string to write
 * @param ... optional format arguments
 *
 * @return the number of characters written
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception UNSUPPORTED_OPERATION_ERROR if network_socket is non-blocking
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define network_socket_write_string(network_socket, string, ...) network_socket_write_string(network_socket, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (network_socket_write_string)(NetworkSocket* network_socket, StringView string, ...);

/**
 * @brief Shuts down one or both directions of a connected network socket.
 *
 * Shutting down a direction prevents further communication in that direction
 * without closing the socket.
 *
 * @param network_socket the network socket
 * @param mode the directions to shut down
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid
 * @exception ILLEGAL_STATE_ERROR if the socket is not connected
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->can_read == false if mode is SOCKET_SHUTDOWN_READ or SOCKET_SHUTDOWN_READ_WRITE.
 * @post network_socket->can_write == false if mode is SOCKET_SHUTDOWN_WRITE or SOCKET_SHUTDOWN_READ_WRITE.
 */
void network_socket_shutdown(NetworkSocket* network_socket, SocketShutdownMode mode);

/**
 * @brief Closes a network socket.
 *
 * @param network_socket the network socket
 *
 * @exception NULL_POINTER_ERROR if network_socket is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @post network_socket->status == SOCKET_CLOSED if closing was successful.
 */
void network_socket_close(NetworkSocket* network_socket);

/**
 * @brief Represents a memory-mapped file shared between processes.
 */
typedef struct {
    byte* data;
    bytes size;
} SharedMemory;

/**
 * @brief Creates a file and maps it into memory for shared access.
 *
 * @param path the path to the file
 * @param size the size of the mapped region
 *
 * @return the shared memory region
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_ALREADY_EXISTS_ERROR if the backing file already exists
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define shared_memory_create(path, size) shared_memory_create(path_view(path), size)

SharedMemory (shared_memory_create)(PathView path, bytes size);

/**
 * @brief Maps an existing file into memory for shared access.
 *
 * @param path the path to the file
 * @param size the size of the mapped region
 *
 * @return the shared memory region
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define shared_memory_map(path, size) shared_memory_map(path_view(path), size)

SharedMemory (shared_memory_map)(PathView path, bytes size);

/**
 * @brief Reads bytes from a shared memory region.
 *
 * @param shared_memory the shared memory region
 * @param buffer the destination buffer
 * @param size the number of bytes to read
 * @param offset the starting offset
 *
 * @return the number of bytes read
 *
 * @exception NULL_POINTER_ERROR if shared_memory or buffer is null
 * @exception INPUT_OUTPUT_ERROR if the offset or size exceeds the mapped region
 */
bytes shared_memory_read(SharedMemory* shared_memory, void* buffer, bytes size, bytes offset);

/**
 * @brief Writes bytes to a shared memory region.
 *
 * @param shared_memory the shared memory region
 * @param buffer the source buffer
 * @param size the number of bytes to write
 * @param offset the starting offset
 *
 * @return the number of bytes written
 *
 * @exception NULL_POINTER_ERROR if shared_memory or buffer is null
 * @exception INPUT_OUTPUT_ERROR if the offset or size exceeds the mapped region
 */
bytes shared_memory_write(SharedMemory* shared_memory, const void* buffer, bytes size, bytes offset);

/**
 * @brief Flushes modifications of a shared memory region to its backing file.
 *
 * @param shared_memory the shared memory region
 *
 * @exception NULL_POINTER_ERROR if shared_memory is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void shared_memory_flush(SharedMemory* shared_memory);

/**
 * @brief Unmaps a shared memory region and releases its resources.
 *
 * @param shared_memory the shared memory region
 *
 * @exception NULL_POINTER_ERROR if shared_memory is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void shared_memory_close(SharedMemory* shared_memory);

#endif

#endif