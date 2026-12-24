#ifndef LIBCDSA_SYSTEM_H
#define LIBCDSA_SYSTEM_H

/**
 * @file system.h
 * @brief Runtime System abstraction.
 */

#include "core/types.h"
#include "core/macros.h"
#include <stdarg.h>

typedef struct String* String;
typedef struct StringView StringView;
typedef struct FileStream FileStream;

/**
 * @brief Returns the system input stream (defaults to stdin).
 *
 * @return the file input stream, or nullptr on failure
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
FileStream* system_input(void);

/**
 * @brief Replaces the system input stream.
 *
 * @param input the new file input stream
 *
 * @exception NULL_POINTER_ERROR if input is null
 */
void system_change_input(FileStream* input);

/**
 * @brief Returns the system output stream (defaults to stdout).
 *
 * @return the file output stream, or nullptr on failure
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
FileStream* system_output(void);

/**
 * @brief Replaces the system output stream.
 *
 * @param output the new file output stream
 *
 * @exception NULL_POINTER_ERROR if output is null
 */
void system_change_output(FileStream* output);

/**
 * @brief Returns the system error stream (defaults to stderr).
 *
 * @return the file error stream, or nullptr on failure
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
FileStream* system_error(void);

/**
 * @brief Replaces the system error stream.
 *
 * @param error the new file error stream
 *
 * @exception NULL_POINTER_ERROR if error is null
 */
void system_change_error(FileStream* error);

/**
 * @brief Reads a single character from the system input stream.
 *
 * @return a char
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
char system_read(void);

/**
 * @brief Reads a string line from the system input stream.
 *
 * @param ... the buffer size (default is 256 bytes)
 *
 * @return the string line
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_read_line(...) system_read_line_(__VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define system_read_line_(size, ...) system_read_line((char[size]){}, size)

String (system_read_line)(char* buffer, bytes size);

/**
 * @brief Writes a string to the system output stream.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write(string, ...) system_write(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write)(StringView string, ...);

/**
 * @brief Writes a string to the system output stream, then terminates the line.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_line(string, ...) system_write_line(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_line)(StringView string, ...);

/**
 * @brief Writes a string to the system error stream.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_error(string, ...) system_write_error(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_error)(StringView string, ...);

/**
 * @brief Writes a string to the system error stream, then terminates the line.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_error_line(string, ...) system_write_error_line(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_error_line)(StringView string, ...);

/**
 * @brief Writes a string to the system output stream.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_variadic(string, parameters) system_write_variadic(string_view(string), parameters)

void (system_write_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system output stream, then terminates the line.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_line_variadic(string, parameters) system_write_line_variadic(string_view(string), parameters)

void (system_write_line_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system error stream.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_error_variadic(string, parameters) system_write_error_variadic(string_view(string), parameters)

void (system_write_error_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system error stream, then terminates the line.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define system_write_error_line_variadic(string, parameters) system_write_error_line_variadic(string_view(string), parameters)

void (system_write_error_line_variadic)(StringView string, va_list parameters);

/**
 * @brief Retrieves an environment variable value as a string.
 *
 * @param name the environment variable name
 *
 * @return the variable value as a string, or nullptr if the variable isn't defined
 *
 * @xception NULL_POINTER_ERROR if name is null
 */
#define system_environment_get(name) system_environment_get(string_view(name))

const char* (system_environment_get)(StringView name);

#ifdef __linux__

/**
 * @brief Sets the string value of an environment variable.
 *
 * @param name the environment variable name
 * @param value the new environment variable value
 *
 * @exception NULL_POINTER_ERROR if name is null
 * @exception ILLEGAL_ARGUMENT_ERROR if name is empty or is the equal sign "="
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the new variable fails
 */
#define system_environment_set(name, value) system_environment_set(string_view(name), string_view(value))

void (system_environment_set)(StringView name, StringView value);

/**
 * @brief Removes an environment variable.
 *
 * @param name the environment variable name
 *
 * @exception NULL_POINTER_ERROR if name is null
 * @exception ILLEGAL_ARGUMENT_ERROR if name is empty or is the equal sign "="
 */
#define system_environment_remove(name) system_environment_remove(string_view(name))

void (system_environment_remove)(StringView name);

#endif

/**
 * @brief Checks whether an environment variable is defined.
 *
 * @param name the environment variable name
 *
 * @return true if the variable is defined, false otherwise
 *
 * @xception NULL_POINTER_ERROR if name is null
 */
#define system_environment_contains(name) system_environment_contains(string_view(name))

bool (system_environment_contains)(StringView name);

/**
 * @brief Retrieves the underlying platform information name.
 *
 * @return the platform name
 */
const char* system_platform_name(void);

/**
 * @brief Retrieves the underlying platform information version.
 *
 * @return the platform version
 */
const char* system_platform_version(void);

/**
 * @brief Retrieves the underlying platform information architecture.
 *
 * @return the platform architecture
 */
const char* system_platform_architecture(void);

#ifdef __linux__

/**
 * @brief Represents a reference to an operating system process.
 */
typedef struct ProcessId ProcessId;

/**
 * @brief Process configuration structure.
 */
typedef struct {
    const char* const* command;
    const char* directory;
    const char* const* environment;
    bool inherit_environment;
    FileStream* input;
    FileStream* output;
    FileStream* error;
} ProcessOptions;

/**
 * @brief Creates an operating system process.
 *
 * @param options the process options
 *
 * @return the process id
 *
 * @exception INPUT_OUTPUT_ERROR if the process cannot be created
 *
 * @note The returned process id must be destroyed with `process_id_destroy()`.
 */
ProcessId* system_process_create(const ProcessOptions* options);

/**
 * @brief Starts an operating system process.
 *
 * @param ... the executable followed by its parameters
 *
 * @return the process id
 *
 * @exception INPUT_OUTPUT_ERROR if the process cannot be started
 *
 * @note The returned process id must be destroyed with `process_id_destroy()`.
 */
#define system_process_start(...) system_process_start(count_args(__VA_ARGS__), __VA_ARGS__)

ProcessId* (system_process_start)(int count, ...);

/**
 * @brief Waits until a process finishes its execution.
 *
 * @param process_id the process id
 *
 * @return 0..255 if the process exits normally
 *         -1 if waiting fails
 *         -N if the process is terminated by signal N
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified process is not a child process
 * @exception INTERRUPTED_ERROR if waiting is interrupted by a signal
 */
int system_process_wait(ProcessId* process_id);

/**
 * @brief Waits for a process to finish its execution until a timeout expires.
 *
 * @param process_id the process id
 * @param timeout the maximum waiting time in milliseconds
 *
 * @return true if the process is still running after the timeout, false otherwise
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified process is not a child process
 */
bool system_process_wait_timeout(ProcessId* process_id, uint64 timeout);

/**
 * @brief Returns a process id for the current running process.
 *
 * @return the process id
 */
ProcessId* system_process_current(void);

/**
 * @brief Returns a process id for the parent process of the current running process.
 *
 * @return the process id
 */
ProcessId* system_process_parent(void);

/**
 * @brief Returns the native identifier of a process.
 *
 * @param process_id the process id
 *
 * @return the native process identifier
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 */
uint64 system_process_id(ProcessId* process_id);

/**
 * @brief Checks whether a process exists.
 *
 * @param process_id the process id
 *
 * @return true if the process exists, false otherwise
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 */
bool system_process_is_alive(ProcessId* process_id);

/**
 * @brief Checks whether two process ids refer to the same process.
 *
 * @param process_id the process id to compare
 * @param other the process id to compare with
 *
 * @return true if both process ids refer to the same process, false otherwise
 *
 * @exception NULL_POINTER_ERROR if either process id is null
 */
bool system_process_equals(ProcessId* process_id, ProcessId* other);

/**
 * @brief Returns the exit code of a terminated process.
 *
 * @param process_id the process id
 *
 * @return the process exit code
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified process does not exist
 * @exception ILLEGAL_STATE_ERROR if the specified process is still running
 */
int system_process_exit_code(ProcessId* process_id);

/**
 * @brief Requests the termination of a process.
 *
 * @param process_id the process id
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified process does not exist
 */
void system_process_terminate(ProcessId* process_id);

/**
 * @brief Forcibly terminates a process.
 *
 * @param process_id the process id
 *
 * @exception NULL_POINTER_ERROR if process_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified process does not exist
 */
void system_process_kill(ProcessId* process_id);

/**
 * @brief Creates a process id to identify an existing running process.
 *
 * @param pid the process native identifier
 *
 * @return newly created process id
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if pid does not identify a valid process
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
ProcessId* process_id_new(intmax pid);

/**
 * @brief Destroys a process identifier.
 *
 * @param process_id_pointer pointer to a process id pointer
 *
 * @exception NULL_POINTER_ERROR if process_id_pointer or *process_id_pointer is null
 *
 * @post *process_id_pointer == nullptr
 */
void process_id_destroy(ProcessId** process_id_pointer);

/**
 * @brief Represents a reference to a thread.
 */
typedef struct ThreadId ThreadId;

/**
 * @brief Creates a thread.
 *
 * @param routine the routine executed by the thread
 * @param ... the routine argument (optional)
 *
 * @return the thread id
 *
 * @exception NULL_POINTER_ERROR if routine is null
 * @exception RESOURCE_UNAVAILABLE_ERROR if the thread cannot be created due to limited resources
 *
 * @note The returned thread id must be destroyed with `thread_id_destroy()`.
 */
#define system_thread_create(function, ...) system_thread_create_(function, __VA_OPT__(__VA_ARGS__,) nullptr)

#define system_thread_create_(function, argument, ...) system_thread_create(function, argument)

ThreadId* (system_thread_create)(void* (*routine)(void*), void* argument);

/**
 * @brief Waits for a thread to terminate.
 *
 * @param thread_id the thread id
 *
 * @return the thread result
 *
 * @exception NULL_POINTER_ERROR if thread_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified thread does not exist
 * @exception ILLEGAL_STATE_ERROR if the specified thread is not joinable or is already being joined
 *                                or joining the thread would cause a deadlock
 */
void* system_thread_join(ThreadId* thread_id);

/**
 * @brief Detaches a thread.
 *
 * @param thread_id the thread id
 *
 * @exception NULL_POINTER_ERROR if thread_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified thread does not exist
 * @exception ILLEGAL_STATE_ERROR if the specified thread is not joinable
 */
void system_thread_detach(ThreadId* thread_id);

/**
 * @brief Requests cancellation of a thread.
 *
 * @param thread_id the thread id
 *
 * @exception NULL_POINTER_ERROR if thread_id is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the specified thread does not exist
 */
void system_thread_interrupt(ThreadId* thread_id);

/**
 * @brief Yields the execution of the current thread.
 */
void system_thread_yield(void);

/**
 * @brief Returns a thread id for the current running thread.
 *
 * @return the thread id
 */
ThreadId* system_thread_current(void);

/**
 * @brief Returns the numeric identifier assigned to a thread.
 *
 * @param thread_id the thread id
 *
 * @return the assigned numeric thread identifier
 *
 * @exception NULL_POINTER_ERROR if thread_id is null
 */
uint64 system_thread_id(ThreadId* thread_id);

/**
 * @brief Checks whether two thread ids refer to the same thread.
 *
 * @param thread_id the thread id to compare
 * @param other the thread id to compare with
 *
 * @return true if both thread ids refer to the same thread, false otherwise
 *
 * @exception NULL_POINTER_ERROR if either thread id is null
 */
bool system_thread_equals(ThreadId* thread_id, ThreadId* other);

/**
 * @brief Terminates the current thread.
 *
 * @param result the thread result
 */
[[noreturn]]
void system_thread_exit(void* result);

/**
 * @brief Suspends the current thread.
 *
 * @param milliseconds the duration in milliseconds
 */
void system_thread_sleep(uint64 milliseconds);

/**
 * @brief Destroys a thread identifier.
 *
 * @param thread_id_pointer pointer to a thread id pointer
 *
 * @exception NULL_POINTER_ERROR if thread_id_pointer or *thread_id_pointer is null
 *
 * @post *thread_id_pointer == nullptr
 */
void thread_id_destroy(ThreadId** thread_id_pointer);

#endif

/**
 * @brief Executes a command line through the system shell.
 *
 * @param command the command
 *
 * @return 0..255 if it exits normally
 *         -1 if operation fails
 *         -N if the process is terminated by signal N
 *
 * @exception NULL_POINTER_ERROR if command is null
 * @exception INPUT_OUTPUT_ERROR if the shell process cannot be created
 *
 * @note On Linux, the return value is POSIX-specific; on other platforms,
 *       the underlying system() status is returned.
 */
#define system_execute(command) system_execute(string_view(command))

int (system_execute)(StringView command);

/**
 * @brief Returns the current system time.
 *
 * @return the number of milliseconds elapsed since the Unix epoch.
 */
uint64 system_current_time(void);

/**
 * @brief Returns a monotonic system time value.
 *
 * @return a time value in nanoseconds suitable for measuring elapsed time.
 */
uint64 system_elapsed_time(void);

/**
 * @brief Terminate the program execution with a status code.
 *
 * @param status the status code
 */
[[noreturn]]
void system_exit(int status);

/**
 * @brief Terminates the program immediately without executing cleanup handlers.
 */
[[noreturn]]
void system_abort(void);

/**
 * @brief Registers a callback to be executed during normal program termination.
 *
 * @param callback the function to execute
 *
 * @exception NULL_POINTER_ERROR if callback is null
 * @exception RESOURCE_UNAVAILABLE_ERROR if registering the callback fails
 */
void system_on_exit(void (*callback)(void));

#endif
