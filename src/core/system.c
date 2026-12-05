#include "core/system.h"

#include "core/file.h"
#include "core/errors.h"
#include "core/constraints.h"
#include "core/string.h"

#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct FileStream {
    FILE* self;
};

static FileStream* system_input_stream;

static FileStream* system_output_stream;

static FileStream* system_error_stream;

FileStream* system_input(void) {
    static FileStream system_standard_input_stream;

    if (!system_input_stream) {
        system_standard_input_stream.self = stdin;
        system_input_stream = &system_standard_input_stream;
    }
    return system_input_stream;
}

void system_change_input(FileStream* input) {
    if (require_non_null(input)) return;
    system_input_stream = input;
}

FileStream* system_output(void) {
    static FileStream system_standard_output_stream;

    if (!system_output_stream) {
        system_standard_output_stream.self = stdout;
        system_output_stream = &system_standard_output_stream;
    }
    return system_output_stream;
}

void system_change_output(FileStream* output) {
    if (require_non_null(output)) return;
    system_output_stream = output;
}

FileStream* system_error(void) {
    static FileStream system_standard_error_stream;

    if (!system_error_stream) {
        system_standard_error_stream.self = stderr;
        system_error_stream = &system_standard_error_stream;
    }
    return system_error_stream;
}

void system_change_error(FileStream* error) {
    if (require_non_null(error)) return;
    system_error_stream = error;
}

char system_read(void) {
    return file_read_char(system_input());
}

String (system_read_line)(char* buffer, bytes size) {
    return (file_read_line)(system_input(), buffer, size);
}

void (system_write)(StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    system_write_variadic(string, parameters);
    va_end(parameters);
}

void (system_write_line)(StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    system_write_line_variadic(string, parameters);
    va_end(parameters);
}

void (system_write_error)(StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    system_write_error_variadic(string, parameters);
    va_end(parameters);
}

void (system_write_error_line)(StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    system_write_error_line_variadic(string, parameters);
    va_end(parameters);
}

void (system_write_variadic)(StringView string, va_list parameters) {
    file_write_string_variadic(system_output(), string, parameters);
}

void (system_write_line_variadic)(StringView string, va_list parameters) {
    file_write_string_variadic(system_output(), string, parameters);
    file_write_char(system_output(), '\n');
}

void (system_write_error_variadic)(StringView string, va_list parameters) {
    file_write_string_variadic(system_error(), string, parameters);
}

void (system_write_error_line_variadic)(StringView string, va_list parameters) {
    file_write_string_variadic(system_error(), string, parameters);
    file_write_char(system_error(), '\n');
}

const char* (system_get_environment_variable)(StringView name) {
    if (require_non_null(name.data)) return nullptr;
    return getenv(name.data);
}

#ifdef __linux__

void (system_set_environment_variable)(StringView name, StringView value) {
    if (require_non_null(name.data)) return;
    if (setenv(name.data, value.data, 1) == -1) {
        switch (errno) {
            case EINVAL:  set_error(ILLEGAL_ARGUMENT_ERROR, "invalid environment variable name");  break;
            case ENOMEM:  set_error(MEMORY_ALLOCATION_ERROR, "insufficient memory");               break;
            default:      unreachable();
        }
    }
}

void (system_remove_environment_variable)(StringView name) {
    if (require_non_null(name.data)) return;
    if (unsetenv(name.data) == 0) {
        return;
    }
    if (errno == EINVAL) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid environment variable name");
    }
}

#endif

const char* system_platform_name(void) {
    #if defined(__linux__)
        return "Linux";
    #else
        return "Unknown";
    #endif
}

#ifdef __linux__
#include <sys/utsname.h>
#endif

const char* system_platform_version(void) {
    #ifdef __linux__
        static struct utsname info;

        if (uname(&info) != 0) {
            return nullptr;
        }
        return info.release;
    #else
        return "unknown";
    #endif
}

const char* system_platform_architecture(void) {
    #if defined(__x86_64__) || defined(_M_X64)
        return "x86_64";
    #elif defined(__aarch64__) || defined(_M_ARM64)
        return "aarch64";
    #elif defined(__i386__) || defined(_M_IX86)
        return "x86";
    #elif defined(__arm__) || defined(_M_ARM)
        return "arm";
    #else
        return "unknown";
    #endif
}

#ifdef __linux__

#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

static void process_execute(const ProcessOptions* options, int error_pipe[2]) {
    close(error_pipe[0]);

    if (options->directory && chdir(options->directory) == -1) {
        goto failure;
    }
    if (options->inherit_environment && options->environment) {
        for (int i = 0; options->environment[i]; i++) {
            const char* entry = options->environment[i];
            const char* separator = strchr(entry, '=');

            if (!separator) {
                continue;
            }
            const bytes length = (separator - entry);
            char* name = strndup(entry, length);

            if (!name) {
                goto failure;
            }
            if (setenv(name, separator + 1, 1) == -1) {
                free(name);
                goto failure;
            }
            free(name);
        }
    }
    if (options->input && dup2(fileno(options->input->self), STDIN_FILENO) == -1) {
        goto failure;
    }
    if (options->output && dup2(fileno(options->output->self), STDOUT_FILENO) == -1) {
        goto failure;
    }
    if (options->error && dup2(fileno(options->error->self), STDERR_FILENO) == -1) {
        goto failure;
    }

    if (options->inherit_environment) {
        execvp(options->command[0], (void*) options->command);
    } else {
        execve(options->command[0], (void*) options->command, (void*) options->environment);
    }

    failure:
        const int error = errno;
        const isize n = write(error_pipe[1], &error, sizeof(error));

        close(error_pipe[1]);
        _exit(n == sizeof(error) ? 127 : 126);
}

ProcessId (system_process_create)(const ProcessOptions* options) {
    int error_pipe[2] = { -1, -1 }, error = 0;

    if (pipe(error_pipe) == -1) {
        goto failure;
    }
    if (fcntl(error_pipe[1], F_SETFD, FD_CLOEXEC) == -1) {
        goto failure;
    }

    const ProcessId process_id = fork();

    if (process_id == -1) {
        goto failure;
    }
    if (process_id == 0) {
        process_execute(options, error_pipe);
    }
    close(error_pipe[1]);

    if (read(error_pipe[0], &error, sizeof(error) != 0)) {
        goto failure;
    }

    close(error_pipe[0]);
    return process_id;

    failure:
        if (error == 0) error = EIO;
        if (error_pipe[0] != -1) close(error_pipe[0]);
        if (error_pipe[1] != -1) close(error_pipe[1]);

        const char* message;
        switch (error) {
            case EAGAIN:
            case ENOMEM:   message = "unable to create process due to limited resources";                   break;
            case ENOSYS:   message = "process creation is not supported by the operating system";           break;
            case EACCES:   message = "permission to access the executable was denied";                      break;
            case ENOENT:   message = "executable not found";                                                break;
            case ENOTDIR:  message = "path component of the executable is not a directory";                 break;
            case ELOOP:    message = "too many symbolic links encountered while resolving the executable";  break;
            case ENOEXEC:  message = "invalid executable format";                                           break;
            case ETXTBSY:  message = "executable is being used by another process";                         break;
            default:       message = "process creation failed due to some undocumented obscure reason";     break;
        }
        set_error(INPUT_OUTPUT_ERROR, message);
        return -1;
}

ProcessId (system_process_start)(int count, ...) {
    va_list parameters = {};
    va_start(parameters, count);

    char* arguments[11];
    for (int i = 0; i < count; i++) {
        arguments[i] = va_arg(parameters, char*);
    }
    arguments[count] = nullptr;
    va_end(parameters);

    return system_process_create(&(ProcessOptions) {
        .command = (const char* const*) arguments,
        .inherit_environment = true
    });
}

int system_process_wait(ProcessId process_id) {
    int status;
    if (waitpid(process_id, &status, 0) == -1) {
        switch (errno) {
            case ECHILD: set_error(ILLEGAL_ARGUMENT_ERROR, "process does not exist or is not a child of the main process"); break;
            case EINTR: set_error(INTERRUPTED_ERROR, "waiting for process completion was interrupted");  break;
            default: unreachable();
        }
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return -WTERMSIG(status);
    }
    return -1;
}

int system_process_wait_timeout(ProcessId process_id, uint64 timeout, bool* timed_out) {
    int status; uint64 elapsed = 0;

    if (timed_out) {
        *timed_out = false;
    }
    while (elapsed <= timeout) {
        const pid_t result = waitpid(process_id, &status, WNOHANG);

        if (result == (pid_t) process_id) {
            if (WIFEXITED(status)) {
                return WEXITSTATUS(status);
            }
            if (WIFSIGNALED(status)) {
                return -WTERMSIG(status);
            }
            return -1;
        }
        if (result == -1) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == ECHILD) {
                set_error(ILLEGAL_ARGUMENT_ERROR, "process does not exist or is not a child of the main process");
            }
            return -1;
        }

        if (elapsed == timeout) {
            break;
        }
        uint64 delay = timeout - elapsed;
        if (delay > 10) {
            delay = 10;
        }
        const struct timespec sleep_time = {
            .tv_sec = delay / 1000,
            .tv_nsec = (delay % 1000) * 1000000
        };
        nanosleep(&sleep_time, NULL);
        elapsed += delay;
    }

    if (timed_out) {
        *timed_out = true;
    }
    return -1;
}

ProcessId system_process_current(void) {
    return getpid();
}

ProcessId system_process_parent(void) {
    return getppid();
}

bool system_process_is_alive(ProcessId process_id) {
    if (kill(process_id, 0) == -1) {
        switch (errno) {
            case ESRCH: return false;
            case EPERM: return true;
            default: unreachable();
        }
    }
    return true;
}

void system_process_terminate(ProcessId process_id) {
    if (kill(process_id, SIGTERM) == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no child process exists with the specified id");
    }
}

void system_process_kill(ProcessId process_id) {
    if (kill(process_id, SIGKILL) == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no child process exists with the specified id");
    }
}

#include <pthread.h>

ThreadId (system_thread_create)(void* (*routine)(void*), void* argument) {
    if (require_non_null(routine)) return -1;

    pthread_t thread_id;
    const int status = pthread_create(&thread_id, nullptr, routine, argument);

    if (status != 0) {
        set_error(MEMORY_ALLOCATION_ERROR, "unable to create thread due to limited resources");
        return -1;
    }
    return thread_id;
}

void* system_thread_join(ThreadId thread_id) {
    void* result = nullptr;
    const int status = pthread_join(thread_id, &result);
    if (status != 0) {
        switch (status) {
            case ESRCH: set_error(ILLEGAL_ARGUMENT_ERROR, "no thread with that id found"); break;
            case EINVAL: set_error(ILLEGAL_STATE_ERROR, "thread is not joinable or is already being joined"); break;
            case EDEADLK: set_error(ILLEGAL_STATE_ERROR, "thread cannot be joined without causing deadlock"); break;
            default: unreachable();
        }
    }
    return result;
}

void system_thread_detach(ThreadId thread_id) {
    const int status = pthread_detach(thread_id);
    if (status != 0) {
        switch (status) {
            case ESRCH: set_error(ILLEGAL_ARGUMENT_ERROR, "no thread with that id found"); break;
            case EINVAL: set_error(ILLEGAL_STATE_ERROR, "thread is not joinable"); break;
            default: unreachable();
        }
    }
}

void system_thread_interrupt(ThreadId thread_id) {
    if (pthread_cancel(thread_id) != 0) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no thread with that id found");
    }
}

void system_thread_yield(void) {
    sched_yield();
}

ThreadId system_thread_current(void) {
    return pthread_self();
}

void system_thread_exit(void* result) {
    pthread_exit(result);
}

void system_thread_sleep(uint64 milliseconds) {
    struct timespec remaining = {
        .tv_sec = milliseconds / 1000,
        .tv_nsec = (milliseconds % 1000) * 1000000
    };
    while (nanosleep(&remaining, &remaining) == -1 && errno == EINTR) {}
}

#endif

int (system_execute)(StringView command) {
    if (require_non_null(command.data)) return -1;

    const int status = system(command.data);
    if (status == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return -1;
    }
#ifdef __linux__
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return -WTERMSIG(status);
    }
    set_error(INPUT_OUTPUT_ERROR, "unknown process termination status");
    return -1;
#else
    return status;
#endif
}

uint64 system_current_time(void) {
    struct timespec time;
    clock_gettime(CLOCK_REALTIME, &time);

    return (uint64) time.tv_sec * 1000
         + (uint64) time.tv_nsec / 1000000;
}

uint64 system_elapsed_time(void) {
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);

    return (uint64) time.tv_sec * 1000000000
         + (uint64) time.tv_nsec;
}

void system_exit(int status) {
    exit(status);
}