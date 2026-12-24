#include "core/system.h"

#include "core/file.h"
#include "core/errors.h"
#include "core/constraints.h"
#include "core/memory.h"
#include "core/string.h"

#include <errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>

#ifdef __linux__

#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>

#endif

extern FileStream* file_new(void* handle);

static FileStream* input_stream;

static FileStream* output_stream;

static FileStream* error_stream;

FileStream* system_input(void) {
    if (!input_stream) {
        input_stream = file_new(stdin);
    }
    if (!input_stream) {
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize input stream");
    }
    return input_stream;
}

void system_change_input(FileStream* input) {
    if (require_non_null(input)) return;

    input_stream = input;
}

FileStream* system_output(void) {
    if (!output_stream) {
        output_stream = file_new(stdout);
    }
    if (!output_stream) {
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize output stream");
    }
    return output_stream;
}

void system_change_output(FileStream* output) {
    if (require_non_null(output)) return;

    output_stream = output;
}

FileStream* system_error(void) {
    if (!error_stream) {
        error_stream = file_new(stderr);
    }
    if (!error_stream) {
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize error stream");
    }
    return error_stream;
}

void system_change_error(FileStream* error) {
    if (require_non_null(error)) return;

    error_stream = error;
}

char system_read(void) {
    FileStream* stream = system_input();

    if (!stream) return END_OF_STREAM;

    return file_read_char(stream);
}

String (system_read_line)(char* buffer, bytes size) {
    FileStream* stream = system_input();

    if (!stream) return nullptr;

    return (file_read_line)(stream, buffer, size);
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
    FileStream* stream = system_output();

    if (!stream) return;

    file_write_string_variadic(stream, string, parameters);
}

void (system_write_line_variadic)(StringView string, va_list parameters) {
    FileStream* stream = system_output();

    if (!stream) return;

    file_write_string_variadic(stream, string, parameters);
    file_write_char(stream, '\n');
}

void (system_write_error_variadic)(StringView string, va_list parameters) {
    FileStream* stream = system_error();

    if (!stream) return;

    file_write_string_variadic(stream, string, parameters);
}

void (system_write_error_line_variadic)(StringView string, va_list parameters) {
    FileStream* stream = system_error();

    if (!stream) return;

    file_write_string_variadic(stream, string, parameters);
    file_write_char(stream, '\n');
}

const char* (system_environment_get)(StringView name) {
    if (require_non_null(name.data)) return nullptr;
    return getenv(name.data);
}

#ifdef __linux__

void (system_environment_set)(StringView name, StringView value) {
    if (require_non_null(name.data)) return;
    if (setenv(name.data, value.data, 1) == -1) {
        switch (errno) {
            case EINVAL:  set_error(ILLEGAL_ARGUMENT_ERROR, "invalid environment variable name");  break;
            case ENOMEM:  set_error(MEMORY_ALLOCATION_ERROR, "insufficient memory");               break;
            default:      unreachable();
        }
    }
}

void (system_environment_remove)(StringView name) {
    if (require_non_null(name.data)) return;
    if (unsetenv(name.data) == 0) {
        return;
    }
    if (errno == EINVAL) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid environment variable name");
    }
}

#endif

bool (system_environment_contains)(StringView name) {
    if (require_non_null(name.data)) return false;
    return getenv(name.data) != nullptr;
}

const char* system_platform_name(void) {
    #if defined(__linux__)
        return "Linux";
    #else
        return "Unknown";
    #endif
}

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

struct ProcessId {
    pid_t self;
    int exit_code;
};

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
    if (options->input && dup2(file_descriptor(options->input), STDIN_FILENO) == -1) {
        goto failure;
    }
    if (options->output && dup2(file_descriptor(options->output), STDOUT_FILENO) == -1) {
        goto failure;
    }
    if (options->error && dup2(file_descriptor(options->error), STDERR_FILENO) == -1) {
        goto failure;
    }

    if (options->inherit_environment) {
        execvp(options->command[0], (void*) options->command);
    } else {
        execve(options->command[0], (void*) options->command, (void*) options->environment);
    }

    failure:
        const int error = errno;
        const intsize n = write(error_pipe[1], &error, sizeof(error));

        close(error_pipe[1]);
        _exit(n == sizeof(error) ? 127 : 126);
}

ProcessId* (system_process_create)(const ProcessOptions* options) {
    int error_pipe[2] = { -1, -1 }, error = 0;

    if (pipe(error_pipe) == -1) {
        goto failure;
    }
    if (fcntl(error_pipe[1], F_SETFD, FD_CLOEXEC) == -1) {
        goto failure;
    }

    ProcessId* process_id = memory_try_alloc(sizeof(ProcessId));

    if (!process_id) {
        errno = ENOMEM;
        goto failure;
    }

    const pid_t pid = fork();

    if (pid == -1) {
        goto failure;
    }
    if (pid == 0) {
        process_execute(options, error_pipe);
    }
    process_id->self = pid;
    process_id->exit_code = -1;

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
        return nullptr;
}

ProcessId* (system_process_start)(int count, ...) {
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

int system_process_wait(ProcessId* process_id) {
    if (require_non_null(process_id)) return -1;

    int status;
    if (waitpid(process_id->self, &status, 0) == -1) {
        switch (errno) {
            case ECHILD: set_error(ILLEGAL_ARGUMENT_ERROR, "process does not exist or is not a child of the main process"); break;
            case EINTR: set_error(INTERRUPTED_ERROR, "waiting for process completion was interrupted");  break;
            default: unreachable();
        }
        return -1;
    }
    if (WIFEXITED(status)) {
        process_id->exit_code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status)) {
        process_id->exit_code = -WTERMSIG(status);
    }
    return process_id->exit_code;
}

bool system_process_wait_timeout(ProcessId* process_id, uint64 timeout) {
    if (require_non_null(process_id)) return -1;

    int status; uint64 elapsed = 0;

    while (elapsed <= timeout) {
        const pid_t result = waitpid(process_id->self, &status, WNOHANG);

        if (result == process_id->self) {
            if (WIFEXITED(status)) {
                process_id->exit_code = WEXITSTATUS(status);
            }
            else if (WIFSIGNALED(status)) {
                process_id->exit_code = -WTERMSIG(status);
            }
            return false;
        }
        if (result == -1) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == ECHILD) {
                set_error(ILLEGAL_ARGUMENT_ERROR, "process does not exist or is not a child of the main process");
            }
            return false;
        }

        if (elapsed == timeout) {
            return true;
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
    unreachable();
}

ProcessId* system_process_current(void) {
    static ProcessId current_process = { .exit_code = -1 };

    current_process.self = getpid();

    return &current_process;
}

ProcessId* system_process_parent(void) {
    static ProcessId parent_process = { .exit_code = -1 };

    parent_process.self = getppid();

    return &parent_process;
}

uint64 system_process_id(ProcessId* process_id) {
    if (require_non_null(process_id)) return 0;

    return process_id->self;
}

bool system_process_is_alive(ProcessId* process_id) {
    if (require_non_null(process_id)) return false;

    if (kill(process_id->self, 0) == -1) {
        switch (errno) {
            case ESRCH: return false;
            case EPERM: return true;
            default: unreachable();
        }
    }
    return true;
}

bool system_process_equals(ProcessId* process_id, ProcessId* other) {
    if (require_non_null(process_id)) return false;
    if (require_non_null(other)) return false;

    return process_id->self == other->self;
}

int system_process_exit_code(ProcessId* process_id) {
    if (require_non_null(process_id)) return -1;

    if (process_id->exit_code != -1) {
        return process_id->exit_code;
    }

    if (kill(process_id->self, 0) == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "process does not exist or is not a child of the main process");
    } else {
        set_error(ILLEGAL_STATE_ERROR, "cannot retrieve exit code before process termination");
    }
    return -1;
}

void system_process_terminate(ProcessId* process_id) {
    if (require_non_null(process_id)) return;

    if (kill(process_id->self, SIGTERM) == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no child process exists with the specified id");
    }
}

void system_process_kill(ProcessId* process_id) {
    if (require_non_null(process_id)) return;

    if (kill(process_id->self, SIGKILL) == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no child process exists with the specified id");
    }
}

ProcessId* process_id_new(intmax pid) {
    if (kill(pid, 0) == -1 && errno == ESRCH) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "pid does not identify a valid process");
        return nullptr;
    }

    ProcessId* process_id = memory_try_alloc(sizeof(ProcessId));

    if (!process_id) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for process id");
        return nullptr;
    }

    process_id->self = pid;
    process_id->exit_code = -1;

    return process_id;
}

void process_id_destroy(ProcessId** process_id_pointer) {
    if (require_non_null(process_id_pointer)) return;
    if (require_non_null(*process_id_pointer)) return;

    ProcessId* process_id = *process_id_pointer;

    memory_dealloc(process_id);
    *process_id_pointer = nullptr;
}

struct ThreadId {
    pthread_t self;
    void* argument;
    void* (*routine)(void*);
    uint64 value;
};

static atomic_uint_fast64_t next_thread_id_value = 2;

static thread_local uint64 current_thread_id_value = 1;

static void* thread_start(void* raw_thread_id) {
    ThreadId* thread_id = raw_thread_id;

    current_thread_id_value = next_thread_id_value++;

    thread_id->value = current_thread_id_value;

    return thread_id->routine(thread_id->argument);
}

ThreadId* (system_thread_create)(void* (*routine)(void*), void* argument) {
    if (require_non_null(routine)) return nullptr;

    ThreadId* thread_id = memory_try_alloc(sizeof(ThreadId));

    if (!thread_id) {
        goto failure;
    }

    thread_id->routine = routine;
    thread_id->argument = argument;

    const int status = pthread_create(&thread_id->self, nullptr, thread_start, thread_id);

    if (status != 0) {
        goto failure;
    }
    return thread_id;

    failure:
        if (thread_id) memory_dealloc(thread_id);
        set_error(RESOURCE_UNAVAILABLE_ERROR, "unable to create thread due to limited resources");
        return nullptr;
}

void* system_thread_join(ThreadId* thread_id) {
    if (require_non_null(thread_id)) return nullptr;
    void* result = nullptr;

    const int status = pthread_join(thread_id->self, &result);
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

void system_thread_detach(ThreadId* thread_id) {
    if (require_non_null(thread_id)) return;
    const int status = pthread_detach(thread_id->self);

    if (status != 0) {
        switch (status) {
            case ESRCH: set_error(ILLEGAL_ARGUMENT_ERROR, "no thread with that id found"); break;
            case EINVAL: set_error(ILLEGAL_STATE_ERROR, "thread is not joinable"); break;
            default: unreachable();
        }
    }
}

void system_thread_interrupt(ThreadId* thread_id) {
    if (require_non_null(thread_id)) return;

    if (pthread_cancel(thread_id->self) != 0) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "no thread with that id found");
    }
}

void system_thread_yield(void) {
    sched_yield();
}

ThreadId* system_thread_current(void) {
    static thread_local ThreadId current_thread;

    current_thread.self = pthread_self();
    current_thread.value = current_thread_id_value;

    return &current_thread;
}

uint64 system_thread_id(ThreadId* thread_id) {
    if (require_non_null(thread_id)) return 0;

    return thread_id->value;
}

bool system_thread_equals(ThreadId* thread_id, ThreadId* other) {
    if (require_non_null(thread_id)) return false;
    if (require_non_null(other)) return false;

    return pthread_equal(thread_id->self, other->self);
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

void thread_id_destroy(ThreadId** thread_id_pointer) {
    if (require_non_null(thread_id_pointer)) return;
    if (require_non_null(*thread_id_pointer)) return;

    ThreadId* thread_id = *thread_id_pointer;

    memory_dealloc(thread_id);
    *thread_id_pointer = nullptr;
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

void system_abort(void) {
    abort();
}

void system_on_exit(void (*callback)(void)) {
    if (require_non_null(callback)) return;

    if (atexit(callback) != 0) {
        set_error(RESOURCE_UNAVAILABLE_ERROR, "failed to register callback");
    }
}