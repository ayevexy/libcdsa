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
    FileStream* streams[2];

    int fd[2];
    if (pipe2(fd, O_CLOEXEC) == -1) {
        goto failure;
    }

    streams[0] = file_stream_new(fdopen(fd[0], "r"));
    if (!streams[0]) {
        goto failure;
    }
    streams[1] = file_stream_new(fdopen(fd[1], "w"));
    if (!streams[1]) {
        goto failure;
    }

    return (Pipe) {
        .read = streams[0],
        .write = streams[1]
    };

    failure:
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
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

#endif