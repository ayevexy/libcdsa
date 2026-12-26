#define _GNU_SOURCE
#include "util/ipc.h"

#ifdef __linux__

#include "core/errors.h"
#include "core/string.h"
#include "core/file.h"

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <poll.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/mman.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>

extern FileStream* file_new(void* handle);

Pipe pipe_create(void) {
    FILE* files[2] = {};
    FileStream* streams[2] = {};

    int fd[2];
    if (pipe2(fd, O_CLOEXEC) == -1) {
        goto failure;
    }

    files[0] = fdopen(fd[0], "r");
    if (!files[0]) {
        close(fd[0]);
        close(fd[1]);
        goto failure;
    }

    files[1] = fdopen(fd[1], "w");
    if (!files[1]) {
        close(fd[1]);
        goto failure;
    }

    streams[0] = file_new(files[0]);
    if (!streams[0]) {
        goto failure;
    }
    files[0] = nullptr;

    streams[1] = file_new(files[1]);
    if (!streams[1]) {
        goto failure;
    }
    files[1] = nullptr;

    return (Pipe) {
        .read = streams[0],
        .write = streams[1]
    };

    failure:
        const int error = errno;

        if (streams[0]) file_close(streams[0]);
        if (streams[1]) file_close(streams[1]);

        if (files[0]) fclose(files[0]);
        if (files[1]) fclose(files[1]);

        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));
        return (Pipe) {};
}

bytes pipe_read(Pipe* pipe, void* buffer, bytes size) {
    if (require_non_null(pipe)) return 0;

    return file_read(pipe->read, buffer, size);
}

String (pipe_read_line)(Pipe* pipe, char* buffer, bytes size) {
    if (require_non_null(pipe)) return nullptr;

    return (file_read_line)(pipe->read, buffer, size);
}

bytes pipe_write(Pipe* pipe, const void* buffer, bytes size) {
    if (require_non_null(pipe)) return 0;

    return file_write(pipe->write, buffer, size);
}

int (pipe_write_string)(Pipe* pipe, StringView string, ...) {
    if (require_non_null(pipe)) return 0;

    va_list parameters = {};
    va_start(parameters, string);

    const int bytes = file_write_string_variadic(pipe->write, string.data, parameters);
    va_end(parameters);

    return bytes;
}

bool pipe_is_open(Pipe* pipe) {
    if (require_non_null(pipe)) return false;

    return pipe_is_read_open(pipe) && pipe_is_write_open(pipe);
}

bool pipe_is_read_open(Pipe* pipe) {
    if (require_non_null(pipe)) return false;

    return pipe->read;
}

bool pipe_is_write_open(Pipe* pipe) {
    if (require_non_null(pipe)) return false;

    return pipe->write;
}

void pipe_close_read(Pipe* pipe) {
    if (require_non_null(pipe)) return;

    if (pipe->read) {
        file_close(pipe->read);
        pipe->read = nullptr;
    }
}

void pipe_close_write(Pipe* pipe) {
    if (require_non_null(pipe)) return;

    if (pipe->write) {
        file_close(pipe->write);
        pipe->write = nullptr;
    }
}

void pipe_close(Pipe* pipe) {
    pipe_close_read(pipe);
    pipe_close_write(pipe);
}

void (named_pipe_create)(StringView name) {
    if (mkfifo(name.data, 0666) == -1 && errno != EEXIST) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

NamedPipe (named_pipe_open)(StringView name, NamedPipeMode mode) {
    if (require_non_null(name.data)) return (NamedPipe) {};

    if (mode != NAMED_PIPE_READ && mode != NAMED_PIPE_WRITE) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid named pipe mode");
        return (NamedPipe) {};
    }

    const int fd = open(name.data, mode == NAMED_PIPE_READ ? O_RDONLY : O_WRONLY);

    if (fd == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (NamedPipe) {};
    }

    FILE* file = fdopen(fd, mode == NAMED_PIPE_READ ? "r" : "w");

    if (!file) {
        close(fd);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (NamedPipe) {};
    }

    FileStream* stream = file_new(file);

    if (!stream) {
        fclose(file);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (NamedPipe) {};
    }

    return (NamedPipe) {
        .stream = stream
    };
}

bytes named_pipe_read(NamedPipe* named_pipe, void* buffer, bytes size) {
    if (require_non_null(named_pipe)) return 0;

    return file_read(named_pipe->stream, buffer, size);
}

String (named_pipe_read_line)(NamedPipe* named_pipe, char* buffer, bytes size) {
    if (require_non_null(named_pipe)) return nullptr;

    return (file_read_line)(named_pipe->stream, buffer, size);
}

bytes named_pipe_write(NamedPipe* named_pipe, const void* buffer, bytes size) {
    if (require_non_null(named_pipe)) return 0;

    return file_write(named_pipe->stream, buffer, size);
}

int (named_pipe_write_string)(NamedPipe* named_pipe, StringView string, ...) {
    if (require_non_null(named_pipe)) return 0;

    va_list parameters = {};
    va_start(parameters, string);

    const int bytes = file_write_string_variadic(named_pipe->stream, string.data, parameters);
    va_end(parameters);

    return bytes;
}

bool named_pipe_is_open(NamedPipe* named_pipe) {
    if (require_non_null(named_pipe)) return false;

    return named_pipe->stream;
}

void named_pipe_close(NamedPipe* named_pipe) {
    if (require_non_null(named_pipe)) return;

    file_close(named_pipe->stream);
    named_pipe->stream = nullptr;
}

static Socket socket_create(int domain) {
    const int fd = socket(domain, SOCK_STREAM, 0);

    if (fd == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    FILE* file = fdopen(fd, "r+");

    setvbuf(file, nullptr, _IONBF, 0);

    if (!file) {
        close(fd);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    FileStream* stream = file_new(file);

    if (!stream) {
        fclose(file);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    return (Socket) {
        .stream = stream,
        .status = SOCKET_IDLE,
        .mode = SOCKET_BLOCKING,
        .can_read = false,
        .can_write = false
    };
}

UnixSocket unix_socket_create(void) {
    return socket_create(AF_UNIX);
}

NetworkSocket network_socket_create(void) {
    return socket_create(AF_INET);
}

void (unix_socket_bind)(UnixSocket* unix_socket, PathView path) {
    if (require_non_null(unix_socket)) return;
    if (require_non_null(path.data)) return;

    if (unix_socket->status != SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not idle");
        return;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX
    };

    if ((uintsize) path.length >= sizeof(address.sun_path)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "socket path is too long");
        return;
    }
    memcpy(address.sun_path, path.data, path.length + 1);

    const int status = bind(file_descriptor(unix_socket->stream), (struct sockaddr*) &address, sizeof(address));

    if (status == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    unix_socket->status = SOCKET_BOUND;
}

void (network_socket_bind)(NetworkSocket* network_socket, StringView host, uint16 port) {
    if (require_non_null(network_socket)) return;
    if (require_non_null(host.data)) return;

    if (network_socket->status != SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not idle");
        return;
    }

    const struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
        .ai_flags = AI_PASSIVE
    };

    struct addrinfo* result = nullptr;
    const int error = getaddrinfo(host.data, nullptr, &hints, &result);

    if (error != 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", gai_strerror(error));
        return;
    }

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr = ((struct sockaddr_in*) result->ai_addr)->sin_addr
    };

    freeaddrinfo(result);

    const int status = bind(file_descriptor(network_socket->stream), (struct sockaddr*) &address, sizeof(address));

    if (status == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    network_socket->status = SOCKET_BOUND;
}

static void (socket_listen)(Socket* socket, int backlog) {
    if (require_non_null(socket)) return;
    if (require_non_negative(backlog)) return;

    if (socket->status != SOCKET_BOUND) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not bound");
        return;
    }
    if (backlog == 0) {
        backlog = SOMAXCONN;
    }
    if (listen(file_descriptor(socket->stream), backlog) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    socket->status = SOCKET_LISTENING;
}

void (unix_socket_listen)(UnixSocket* unix_socket, int backlog) {
    socket_listen(unix_socket, backlog);
}

void (network_socket_listen)(NetworkSocket* network_socket, int backlog) {
    socket_listen(network_socket, backlog);
}

static Socket socket_accept(Socket* socket) {
    if (require_non_null(socket)) return (Socket) {};

    if (socket->status != SOCKET_LISTENING) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not listening");
        return (Socket) {};
    }

    const int flags = SOCK_CLOEXEC | (socket->mode == SOCKET_NONBLOCKING ? SOCK_NONBLOCK : 0);

    int fd;
    do {
        fd = accept4(file_descriptor(socket->stream), nullptr, nullptr, flags);
    } while (fd == -1 && errno == EINTR);

    if (fd == -1) {
        if (socket->mode == SOCKET_NONBLOCKING && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return (Socket) {};
        }
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    FILE* file = fdopen(fd, "r+");

    setvbuf(file, nullptr, _IONBF, 0);

    if (!file) {
        close(fd);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    FileStream* stream = file_new(file);

    if (!stream) {
        fclose(file);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (Socket) {};
    }

    return (Socket) {
        .stream = stream,
        .status = SOCKET_CONNECTED,
        .mode = socket->mode,
        .can_read = true,
        .can_write = true
    };
}

UnixSocket unix_socket_accept(UnixSocket* unix_socket) {
    return socket_accept(unix_socket);
}

NetworkSocket network_socket_accept(NetworkSocket* network_socket) {
    return socket_accept(network_socket);
}

bool (unix_socket_connect)(UnixSocket* unix_socket, PathView path) {
    if (require_non_null(unix_socket)) return false;
    if (require_non_null(path.data)) return false;

    if (unix_socket->status != SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not idle");
        return false;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX
    };

    if ((uintsize) path.length >= sizeof(address.sun_path)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "socket path is too long");
        return false;
    }
    memcpy(address.sun_path, path.data, path.length + 1);

    const int status = connect(file_descriptor(unix_socket->stream), (struct sockaddr*) &address, sizeof(address));

    if (status == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS) {
            unix_socket->status = SOCKET_PENDING;
            return false;
        }
        switch (errno) {
            case EISCONN: set_error(ILLEGAL_STATE_ERROR, "socket already connected"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        unix_socket->status = SOCKET_REFUSED;
        return false;
    }
    unix_socket->status = SOCKET_CONNECTED;
    unix_socket->can_read = true;
    unix_socket->can_write = true;

    return true;
}

bool (network_socket_connect)(NetworkSocket* network_socket, StringView host, uint16 port) {
    if (require_non_null(network_socket)) return false;
    if (require_non_null(host.data)) return false;

    if (network_socket->status != SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not idle");
        return false;
    }

    char hostname[256];

    if ((uintsize) host.length >= sizeof(hostname)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "host name is too long");
        return false;
    }

    memcpy(hostname, host.data, host.length);
    hostname[host.length] = '\0';

    char service[6];
    snprintf(service, sizeof(service), "%u", port);

    const struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM
    };

    struct addrinfo* result = nullptr;
    const int error = getaddrinfo(hostname, service, &hints, &result);

    if (error != 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", gai_strerror(error));
        return false;
    }
    const int status = connect(file_descriptor(network_socket->stream), result->ai_addr, result->ai_addrlen);

    freeaddrinfo(result);

    if (status == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS) {
            network_socket->status = SOCKET_PENDING;
            return false;
        }
        switch (errno) {
            case EISCONN:
                set_error(ILLEGAL_STATE_ERROR, "socket already connected");
                break;
            default:
                set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
                break;
        }
        network_socket->status = SOCKET_REFUSED;
        return false;
    }
    network_socket->status = SOCKET_CONNECTED;
    network_socket->can_read = true;
    network_socket->can_write = true;

    return true;
}

static void socket_set_mode(Socket* socket, SocketMode mode) {
    if (require_non_null(socket)) return;

    if (socket->status == SOCKET_CLOSED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is closed");
        return;
    }

    if (mode != SOCKET_BLOCKING && mode != SOCKET_NONBLOCKING) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid socket mode");
        return;
    }

    int flags = fcntl(file_descriptor(socket->stream), F_GETFL, 0);

    if (flags == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    switch (mode) {
        case SOCKET_BLOCKING: flags &= ~O_NONBLOCK; break;
        case SOCKET_NONBLOCKING: flags |= O_NONBLOCK; break;
        default: unreachable();
    }

    if (fcntl(file_descriptor(socket->stream), F_SETFL, flags) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    socket->mode = mode;
}

void unix_socket_set_mode(UnixSocket* unix_socket, SocketMode mode) {
    socket_set_mode(unix_socket, mode);
}

void network_socket_set_mode(NetworkSocket* network_socket, SocketMode mode) {
    socket_set_mode(network_socket, mode);
}

static bool socket_apply_options(Socket* socket) {
    if (require_non_null(socket)) return false;

    const int fd = file_descriptor(socket->stream);
    const SocketOptions options = socket->options;

    const int reuse_address = options.reuse_address;
    const int reuse_port = options.reuse_port;
    const int keep_alive = options.keep_alive;
    const int broadcast = options.broadcast;
    const int receive_buffer = options.receive_buffer;
    const int send_buffer = options.send_buffer;
    const struct timeval receive_timeout = { .tv_sec = options.receive_timeout, .tv_usec = 0 };
    const struct timeval send_timeout = { .tv_sec = options.send_timeout, .tv_usec = 0 };

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &reuse_port, sizeof(reuse_port)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &keep_alive, sizeof(keep_alive)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &receive_buffer, sizeof(receive_buffer)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &send_buffer, sizeof(send_buffer)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &receive_timeout, sizeof(receive_timeout)) == -1 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout)) == -1
    ) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return false;
    }
    return true;
}

void unix_socket_apply_options(UnixSocket* unix_socket) {
    socket_apply_options(unix_socket);
}

void network_socket_apply_options(NetworkSocket* network_socket) {
    const bool applied = socket_apply_options(network_socket);

    if (!applied) return;

    const int fd = file_descriptor(network_socket->stream);
    const int tcp_no_delay = network_socket->options.tcp_no_delay;

    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &tcp_no_delay, sizeof(tcp_no_delay)) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

static bool socket_check_connection(Socket* socket) {
    if (require_non_null(socket)) return false;

    if (socket->status != SOCKET_PENDING) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not pending");
        return false;
    }

    struct pollfd descriptor = {
        .fd = file_descriptor(socket->stream),
        .events = POLLOUT
    };

    int result;
    do {
        result = poll(&descriptor, 1, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return false;
    }

    if (result == 0) return false;

    int error = 0; socklen_t length = sizeof(error);

    if (getsockopt(descriptor.fd, SOL_SOCKET, SO_ERROR, &error, &length) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return false;
    }

    if (error != 0) {
        socket->status = SOCKET_REFUSED;
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));
        return false;
    }

    socket->status = SOCKET_CONNECTED;
    socket->can_read = true;
    socket->can_write = true;

    return true;
}

bool unix_socket_check_connection(UnixSocket* unix_socket) {
    return socket_check_connection(unix_socket);
}

bool network_socket_check_connection(NetworkSocket* network_socket) {
    return socket_check_connection(network_socket);
}

static intsize socket_read(Socket* socket, void* buffer, bytes size) {
    if (require_non_null(socket)) return 0;
    if (require_non_null(buffer)) return 0;

    if (socket->status != SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not connected");
        return 0;
    }
    if (!socket->can_read) return 0;

    ssize_t read;
    do {
        read = recv(file_descriptor(socket->stream), buffer, size, 0);
    } while (read == -1 && errno == EINTR);

    if (read == -1 && errno != EAGAIN && errno != EWOULDBLOCK) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return read;
}

intsize unix_socket_read(UnixSocket* unix_socket, void* buffer, bytes size) {
    return socket_read(unix_socket, buffer, size);
}

intsize network_socket_read(NetworkSocket* network_socket, void* buffer, bytes size) {
    return socket_read(network_socket, buffer, size);
}

static String (socket_read_line)(Socket* socket, char* buffer, bytes size) {
    if (require_non_null(socket)) return nullptr;

    if (socket->status != SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not connected");
        return nullptr;
    }
    if (!socket->can_read) return nullptr;

    if (socket->mode == SOCKET_NONBLOCKING) {
        set_error(UNSUPPORTED_OPERATION_ERROR, "socket is non-blocking");
        return nullptr;
    }
    return (file_read_line)(socket->stream, buffer, size);
}

String (unix_socket_read_line)(UnixSocket* unix_socket, char* buffer, bytes size) {
    return socket_read_line(unix_socket, buffer, size);
}

String (network_socket_read_line)(NetworkSocket* network_socket, char* buffer, bytes size) {
    return socket_read_line(network_socket, buffer, size);
}

static intsize socket_write(Socket* socket, const void* buffer, bytes size) {
    if (require_non_null(socket)) return 0;
    if (require_non_null(buffer)) return 0;

    if (socket->status != SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not connected");
        return 0;
    }
    if (!socket->can_write) return 0;

    ssize_t written;
    do {
        written = send(file_descriptor(socket->stream), buffer, size, MSG_NOSIGNAL);
    } while (written == -1 && errno == EINTR);

    if (written == -1 && errno != EAGAIN && errno != EWOULDBLOCK) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return written;
}

intsize unix_socket_write(UnixSocket* unix_socket, const void* buffer, bytes size) {
    return socket_write(unix_socket, buffer, size);
}

intsize network_socket_write(NetworkSocket* network_socket, const void* buffer, bytes size) {
    return socket_write(network_socket, buffer, size);
}

static int (socket_write_string)(Socket* socket, StringView string, va_list parameters) {
    if (require_non_null(socket)) return 0;

    if (socket->status != SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not connected");
        return 0;
    }
    if (!socket->can_write) return 0;

    if (socket->mode == SOCKET_NONBLOCKING) {
        set_error(UNSUPPORTED_OPERATION_ERROR, "socket is non-blocking");
        return 0;
    }
    return file_write_string_variadic(socket->stream, string.data, parameters);
}

int (unix_socket_write_string)(UnixSocket* unix_socket, StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    const int result = socket_write_string(unix_socket, string, parameters);
    va_end(parameters);

    return result;
}

int (network_socket_write_string)(NetworkSocket* network_socket, StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    const int result = socket_write_string(network_socket, string, parameters);
    va_end(parameters);

    return result;
}

static void socket_shutdown(Socket* socket, SocketShutdownMode mode) {
    if (require_non_null(socket)) return;

    int how;

    switch (mode) {
        case SOCKET_SHUTDOWN_READ: how = SHUT_RD; break;
        case SOCKET_SHUTDOWN_WRITE: how = SHUT_WR;  break;
        case SOCKET_SHUTDOWN_READ_WRITE: how = SHUT_RDWR; break;
        default:
            set_error(ILLEGAL_ARGUMENT_ERROR, "invalid  socket shutdown mode");
            return;
    }

    if (socket->status != SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "socket is not connected");
        return;
    }

    if (shutdown(file_descriptor(socket->stream), how) == -1) {
        switch (errno) {
            case ENOTCONN: set_error(ILLEGAL_STATE_ERROR, " socket not connected"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        return;
    }

    switch (mode) {
        case SOCKET_SHUTDOWN_READ:
            socket->can_read = false;
            break;
        case SOCKET_SHUTDOWN_WRITE:
            socket->can_write = false;
            break;
        case SOCKET_SHUTDOWN_READ_WRITE:
            socket->can_read = false;
            socket->can_write = false;
            break;
    }
}

void unix_socket_shutdown(UnixSocket* unix_socket, SocketShutdownMode mode) {
    socket_shutdown(unix_socket, mode);
}

void network_socket_shutdown(NetworkSocket* network_socket, SocketShutdownMode mode) {
    socket_shutdown(network_socket, mode);
}

static void socket_close(Socket* socket) {
    if (require_non_null(socket)) return;

    file_close(socket->stream);
    socket->stream = nullptr;

    socket->status = SOCKET_CLOSED;
    socket->can_read = false;
    socket->can_write = false;
}

void unix_socket_close(UnixSocket* unix_socket) {
    socket_close(unix_socket);
}

void network_socket_close(NetworkSocket* network_socket) {
    socket_close(network_socket);
}

static SharedMemory shared_memory_open(PathView path, bytes size, bool create) {
    if (require_non_null(path.data)) return (SharedMemory) {};

    const off_t file_size = (off_t) size;

    if (size == 0 || file_size < 0 || (bytes) file_size != size) {
        set_error(INPUT_OUTPUT_ERROR, "invalid shared memory size");
        return (SharedMemory) {};
    }

    const int flags = O_RDWR | (create ? O_CREAT | O_EXCL : 0);
    const int descriptor = open(path.data, flags, 0666);
    bool created = false;

    if (descriptor == -1) {
        goto failure;
    }

    created = create;

    if (create && ftruncate(descriptor, file_size) == -1) {
        goto failure;
    }

    if (!create) {
        struct stat status;
        if (fstat(descriptor, &status) == -1) {
            goto failure;
        }
        if (status.st_size < 0 || (uintmax) status.st_size < size) {
            errno = EINVAL;
            goto failure;
        }
    }

    const void* buffer = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, descriptor, 0);

    if (buffer == MAP_FAILED) {
        goto failure;
    }

    close(descriptor);

    return (SharedMemory) {
        .data = (byte*) buffer,
        .size = size
    };

    failure:
        const int error = errno;
        if (descriptor != -1) close(descriptor);

        if (created) unlink(path.data);

        if (error == EEXIST) set_error(FILE_ALREADY_EXISTS_ERROR, "file already exists");
        else set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));

        return (SharedMemory) {};
}

SharedMemory (shared_memory_create)(PathView path, bytes size) {
    return shared_memory_open(path, size, true);
}

SharedMemory (shared_memory_map)(PathView path, bytes size) {
    return shared_memory_open(path, size, false);
}

bytes shared_memory_read(SharedMemory* shared_memory, void* buffer, bytes size, bytes offset) {
    if (require_non_null(shared_memory)) return 0;
    if (require_non_null(buffer)) return 0;

    if (offset > shared_memory->size || size > shared_memory->size - offset) {
        set_error(INPUT_OUTPUT_ERROR, "read exceeds shared memory bounds");
        return 0;
    }

    memcpy(buffer, shared_memory->data + offset, size);
    return size;
}

bytes shared_memory_write(SharedMemory* shared_memory, const void* buffer, bytes size, bytes offset) {
    if (require_non_null(shared_memory)) return 0;
    if (require_non_null(buffer)) return 0;

    if (offset > shared_memory->size || size > shared_memory->size - offset) {
        set_error(INPUT_OUTPUT_ERROR, "write exceeds shared memory bounds");
        return 0;
    }

    memcpy(shared_memory->data + offset, buffer, size);
    return size;
}

void shared_memory_flush(SharedMemory* shared_memory) {
    if (require_non_null(shared_memory)) return;

    if (msync(shared_memory->data, shared_memory->size, MS_SYNC) == - 1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

void shared_memory_close(SharedMemory* shared_memory) {
    if (require_non_null(shared_memory)) return;

    if (munmap(shared_memory->data, shared_memory->size) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    shared_memory->data = nullptr;
    shared_memory->size = 0;
}

#endif