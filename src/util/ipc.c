#define _GNU_SOURCE
#include "util/ipc.h"

#ifdef __linux__

#include "core/errors.h"
#include "core/constraints.h"
#include "core/memory.h"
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

struct FileStream {
    FILE* self;
};

static FileStream* file_stream_new(FILE* self) {
    FileStream* file = memory_try_alloc(sizeof(FileStream));
    if (!file) {
        return nullptr;
    }
    file->self = self;
    return file;
}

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

    streams[0] = file_stream_new(files[0]);
    if (!streams[0]) {
        goto failure;
    }
    files[0] = nullptr;

    streams[1] = file_stream_new(files[1]);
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

    FileStream* stream = file_stream_new(file);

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

static int file_descriptor(FileStream* stream) {
    return stream ? fileno(stream->self) : -1;
}

UnixSocket unix_socket_create(void) {
    const int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    FILE* file = fdopen(fd, "r+");

    setvbuf(file, nullptr, _IONBF, 0);

    if (!file) {
        close(fd);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    FileStream* stream = file_stream_new(file);

    if (!stream) {
        fclose(file);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    return (UnixSocket) {
        .stream = stream,
        .status = UNIX_SOCKET_IDLE,
        .mode = UNIX_SOCKET_BLOCKING,
        .can_read = false,
        .can_write = false
    };
}

void (unix_socket_bind)(UnixSocket* unix_socket, PathView path) {
    if (require_non_null(unix_socket)) return;
    if (require_non_null(path.data)) return;

    if (unix_socket->status != UNIX_SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not idle");
        return;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX
    };

    if (path.length >= sizeof(address.sun_path)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "Unix socket path is too long");
        return;
    }
    memcpy(address.sun_path, path.data, path.length + 1);

    const int status = bind(file_descriptor(unix_socket->stream), (struct sockaddr*) &address, sizeof(address));

    if (status == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    unix_socket->status = UNIX_SOCKET_BOUND;
}

void (unix_socket_listen)(UnixSocket* unix_socket, int backlog) {
    if (require_non_null(unix_socket)) return;
    if (require_non_negative(backlog)) return;

    if (unix_socket->status != UNIX_SOCKET_BOUND) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not bound");
        return;
    }
    if (backlog == 0) {
        backlog = SOMAXCONN;
    }
    if (listen(file_descriptor(unix_socket->stream), backlog) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    unix_socket->status = UNIX_SOCKET_LISTENING;
}

UnixSocket unix_socket_accept(UnixSocket* unix_socket) {
    if (require_non_null(unix_socket)) return (UnixSocket) {};

    if (unix_socket->status != UNIX_SOCKET_LISTENING) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not listening");
        return (UnixSocket) {};
    }

    const int flags = SOCK_CLOEXEC | (unix_socket->mode == UNIX_SOCKET_NONBLOCKING ? SOCK_NONBLOCK : 0);

    int fd;
    do {
        fd = accept4(file_descriptor(unix_socket->stream), nullptr, nullptr, flags);
    } while (fd == -1 && errno == EINTR);

    if (fd == -1) {
        if (unix_socket->mode == UNIX_SOCKET_NONBLOCKING && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return (UnixSocket) {};
        }
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    FILE* file = fdopen(fd, "r+");

    setvbuf(file, nullptr, _IONBF, 0);

    if (!file) {
        close(fd);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    FileStream* stream = file_stream_new(file);

    if (!stream) {
        fclose(file);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return (UnixSocket) {};
    }

    return (UnixSocket) {
        .stream = stream,
        .status = UNIX_SOCKET_CONNECTED,
        .mode = unix_socket->mode,
        .can_read = true,
        .can_write = true
    };
}

void (unix_socket_connect)(UnixSocket* unix_socket, PathView path) {
    if (require_non_null(unix_socket)) return;
    if (require_non_null(path.data)) return;

    if (unix_socket->status != UNIX_SOCKET_IDLE) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not idle");
        return;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX
    };

    if (path.length >= sizeof(address.sun_path)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "Unix socket path is too long");
        return;
    }
    memcpy(address.sun_path, path.data, path.length + 1);

    const int status = connect(file_descriptor(unix_socket->stream), (struct sockaddr*) &address, sizeof(address));

    if (status == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS) {
            unix_socket->status = UNIX_SOCKET_PENDING;
            return;
        }
        switch (errno) {
            case EISCONN: set_error(ILLEGAL_STATE_ERROR, "unix_socket already connected"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        unix_socket->status = UNIX_SOCKET_REFUSED;
        return;
    }
    unix_socket->status = UNIX_SOCKET_CONNECTED;
    unix_socket->can_read = true;
    unix_socket->can_write = true;
}

void unix_socket_set_mode(UnixSocket* unix_socket, UnixSocketMode mode) {
    if (require_non_null(unix_socket)) return;

    if (unix_socket->status == UNIX_SOCKET_CLOSED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is closed");
        return;
    }

    if (mode != UNIX_SOCKET_BLOCKING && mode != UNIX_SOCKET_NONBLOCKING) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid socket mode");
        return;
    }

    int flags = fcntl(file_descriptor(unix_socket->stream), F_GETFL, 0);

    if (flags == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    switch (mode) {
        case UNIX_SOCKET_BLOCKING: flags &= ~O_NONBLOCK; break;
        case UNIX_SOCKET_NONBLOCKING: flags |= O_NONBLOCK; break;
        default: unreachable();
    }

    if (fcntl(file_descriptor(unix_socket->stream), F_SETFL, flags) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    unix_socket->mode = mode;
}

void unix_socket_check_connection(UnixSocket* unix_socket) {
    if (require_non_null(unix_socket)) return;

    if (unix_socket->status != UNIX_SOCKET_PENDING) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not pending");
        return;
    }

    struct pollfd descriptor = {
        .fd = file_descriptor(unix_socket->stream),
        .events = POLLOUT
    };

    int result;
    do {
        result = poll(&descriptor, 1, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }

    if (result == 0) return;

    int error = 0; socklen_t length = sizeof(error);

    if (getsockopt(descriptor.fd, SOL_SOCKET, SO_ERROR, &error, &length) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }

    if (error != 0) {
        unix_socket->status = UNIX_SOCKET_REFUSED;
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));
        return;
    }

    unix_socket->status = UNIX_SOCKET_CONNECTED;
    unix_socket->can_read = true;
    unix_socket->can_write = true;
}

intsize unix_socket_read(UnixSocket* unix_socket, void* buffer, bytes size) {
    if (require_non_null(unix_socket)) return 0;
    if (require_non_null(buffer)) return 0;

    if (unix_socket->status != UNIX_SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not connected");
        return 0;
    }
    if (!unix_socket->can_read) return 0;

    ssize_t read;
    do {
        read = recv(file_descriptor(unix_socket->stream), buffer, size, 0);
    } while (read == -1 && errno == EINTR);

    if (read == -1 && errno != EAGAIN && errno != EWOULDBLOCK) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return read;
}

String (unix_socket_read_line)(UnixSocket* unix_socket, char* buffer, bytes size) {
    if (require_non_null(unix_socket)) return nullptr;

    if (unix_socket->status != UNIX_SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not connected");
        return nullptr;
    }
    if (!unix_socket->can_read) return nullptr;

    if (unix_socket->mode == UNIX_SOCKET_NONBLOCKING) {
        set_error(UNSUPPORTED_OPERATION_ERROR, "unix socket is non-blocking");
        return nullptr;
    }
    return (file_read_line)(unix_socket->stream, buffer, size);
}

intsize unix_socket_write(UnixSocket* unix_socket, const void* buffer, bytes size) {
    if (require_non_null(unix_socket)) return 0;
    if (require_non_null(buffer)) return 0;

    if (unix_socket->status != UNIX_SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not connected");
        return 0;
    }
    if (!unix_socket->can_write) return 0;

    ssize_t written;
    do {
        written = send(file_descriptor(unix_socket->stream), buffer, size, MSG_NOSIGNAL);
    } while (written == -1 && errno == EINTR);

    if (written == -1 && errno != EAGAIN && errno != EWOULDBLOCK) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return written;
}

int (unix_socket_write_string)(UnixSocket* unix_socket, StringView string, ...) {
    if (require_non_null(unix_socket)) return 0;

    if (unix_socket->status != UNIX_SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not connected");
        return 0;
    }
    if (!unix_socket->can_write) return 0;

    if (unix_socket->mode == UNIX_SOCKET_NONBLOCKING) {
        set_error(UNSUPPORTED_OPERATION_ERROR, "unix socket is non-blocking");
        return 0;
    }

    va_list parameters = {};
    va_start(parameters, string);

    const int length = file_write_string_variadic(
        unix_socket->stream, string.data, parameters
    );
    va_end(parameters);

    return length;
}

void unix_socket_shutdown(UnixSocket* unix_socket, UnixSocketShutdownMode mode) {
    if (require_non_null(unix_socket)) return;

    int how;

    switch (mode) {
        case UNIX_SOCKET_SHUTDOWN_READ: how = SHUT_RD; break;
        case UNIX_SOCKET_SHUTDOWN_WRITE: how = SHUT_WR;  break;
        case UNIX_SOCKET_SHUTDOWN_READ_WRITE: how = SHUT_RDWR; break;
        default:
            set_error(ILLEGAL_ARGUMENT_ERROR, "invalid Unix socket shutdown mode");
            return;
    }

    if (unix_socket->status != UNIX_SOCKET_CONNECTED) {
        set_error(ILLEGAL_STATE_ERROR, "unix_socket is not connected");
        return;
    }

    if (shutdown(file_descriptor(unix_socket->stream), how) == -1) {
        switch (errno) {
            case ENOTCONN: set_error(ILLEGAL_STATE_ERROR, "Unix socket not connected"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        return;
    }

    switch (mode) {
        case UNIX_SOCKET_SHUTDOWN_READ:
            unix_socket->can_read = false;
            break;
        case UNIX_SOCKET_SHUTDOWN_WRITE:
            unix_socket->can_write = false;
            break;
        case UNIX_SOCKET_SHUTDOWN_READ_WRITE:
            unix_socket->can_read = false;
            unix_socket->can_write = false;
            break;
    }
}

void unix_socket_close(UnixSocket* unix_socket) {
    if (require_non_null(unix_socket)) return;

    file_close(unix_socket->stream);
    unix_socket->stream = nullptr;

    unix_socket->status = UNIX_SOCKET_CLOSED;
    unix_socket->can_read = false;
    unix_socket->can_write = false;
}

#endif