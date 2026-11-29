#ifndef LIBCDSA_SYSTEM_H
#define LIBCDSA_SYSTEM_H

/**
 * @file system.h
 * @brief Runtime System abstraction.
 */

#include "core/types.h"
#include "core/macros.h"
#include <stdarg.h>

typedef struct File File;
typedef struct Error* Error;
typedef struct String* String;
typedef struct StringView StringView;

/**
 * @brief Returns the system input stream (defaults to stdin).
 *
 * @return the file input stream
 */
File* system_input(void);

/**
 * @brief Replaces the system input stream.
 *
 * @param input the new file input stream
 *
 * @exception NULL_POINTER_ERROR if input is null
 */
void system_change_input(File* input);

/**
 * @brief Returns the system output stream (defaults to stdout).
 *
 * @return the file output stream
 */
File* system_output(void);

/**
 * @brief Replaces the system output stream.
 *
 * @param output the new file output stream
 *
 * @exception NULL_POINTER_ERROR if output is null
 */
void system_change_output(File* output);

/**
 * @brief Returns the system error stream (defaults to stderr).
 *
 * @return the file error stream
 */
File* system_error(void);

/**
 * @brief Replaces the system error stream.
 *
 * @param error the new file error stream
 *
 * @exception NULL_POINTER_ERROR if error is null
 */
void system_change_error(File* error);

/**
 * @brief Reads a single character from the system input stream.
 *
 * @return a char
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
char system_read(void);

/**
 * @brief Reads a string line from the system input stream.
 *
 * @param ... the buffer size (default is 256 bytes)
 *
 * @return the string line
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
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
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write(string, ...) system_write(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write)(StringView string, ...);

/**
 * @brief Writes a string to the system output stream, then terminates the line.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_line(string, ...) system_write_line(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_line)(StringView string, ...);

/**
 * @brief Writes a string to the system error stream.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_error(string, ...) system_write_error(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_error)(StringView string, ...);

/**
 * @brief Writes a string to the system error stream, then terminates the line.
 *
 * @param string the string
 * @param ... additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_error_line(string, ...) system_write_error_line(string_view(string) __VA_OPT__(,) __VA_ARGS__)

void (system_write_error_line)(StringView string, ...);

/**
 * @brief Writes a string to the system output stream.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_variadic(string, parameters) system_write_variadic(string_view(string), parameters)

void (system_write_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system output stream, then terminates the line.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_line_variadic(string, parameters) system_write_line_variadic(string_view(string), parameters)

void (system_write_line_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system error stream.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define system_write_error_variadic(string, parameters) system_write_error_variadic(string_view(string), parameters)

void (system_write_error_variadic)(StringView string, va_list parameters);

/**
 * @brief Writes a string to the system error stream, then terminates the line.
 *
 * @param string the string
 * @param parameters additional arguments
 *
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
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
#define system_get_environment_variable(name) system_get_environment_variable(string_view(name))

const char* (system_get_environment_variable)(StringView name);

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
#define system_set_environment_variable(name, value) system_set_environment_variable(string_view(name), string_view(value))

void (system_set_environment_variable)(StringView name, StringView value);

/**
 * @brief Removes an environment variable.
 *
 * @param name the environment variable name
 *
 * @exception NULL_POINTER_ERROR if name is null
 * @exception ILLEGAL_ARGUMENT_ERROR if name is empty or is the equal sign "="
 */
#define system_remove_environment_variable(name) system_remove_environment_variable(string_view(name))

void (system_remove_environment_variable)(StringView name);

#endif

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
 * @brief Represents a process identifier.
 */
typedef intmax ProcessId;

/**
 * @brief Process error constants.
 */
extern const Error PROCESS_CREATION_ERROR;
extern const Error PROCESS_EXECUTION_ERROR;
extern const Error PROCESS_NOT_FOUND_ERROR;
extern const Error PROCESS_ACCESS_DENIED_ERROR;
extern const Error PROCESS_INTERRUPTED_ERROR;

/**
 * @brief Creates an operating system process.
 *
 * If no arguments are provided, the function behaves like fork().
 * Otherwise, the first argument is treated as the executable and the
 * remaining arguments as its parameters.
 *
 * @param ... the executable followed by its parameters (optional)
 *
 * @return the process id, 0 in the child process, or -1 if the operation fails
 *
 * @exception PROCESS_CREATION_ERROR if the process cannot be created
 * @exception PROCESS_EXECUTION_ERROR if the executable cannot be executed
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to execute the executable is denied
 */
#define system_process_create(...) system_process_create(count_args(__VA_ARGS__) __VA_OPT__(,) __VA_ARGS__)

ProcessId (system_process_create)(int count, ...);

/**
 * @brief Waits until a process finishes its execution.
 *
 * @param process_id the process id
 *
 * @return 0..255 if the process exits normally
 *         -1 if waiting fails
 *         -N if the process is terminated by signal N
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process is not a child process
 * @exception PROCESS_INTERRUPTED_ERROR if waiting is interrupted by a signal
 */
int system_process_wait(ProcessId process_id);

/**
 * @brief Waits for a process to finish its execution until a timeout expires.
 *
 * @param process_id the process id
 * @param timeout the maximum waiting time in milliseconds
 * @param timed_out a variable to store whether the timeout expired before the process finished
 *
 * @return 0..255 if the process exits normally
 *         -1 if waiting fails or the timeout expires
 *         -N if the process is terminated by signal N
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process is not a child process
 */
int system_process_wait_timeout(ProcessId process_id, uint64 timeout, bool* timed_out);

/**
 * @brief Returns the current process id.
 *
 * @return the current process id
 */
ProcessId system_process_current(void);

/**
 * @brief Returns the parent process id of the current process.
 *
 * @return the parent process id
 */
ProcessId system_process_parent(void);

/**
 * @brief Checks whether a process exists.
 *
 * @param process_id the process id
 *
 * @return true if the process exists, false otherwise
 */
bool system_process_is_alive(ProcessId process_id);

/**
 * @brief Sends a signal to a process.
 *
 * @param process_id the process id
 * @param signum the signal number
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process does not exist
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to signal the process is denied
 * @exception ILLEGAL_ARGUMENT_ERROR if the signal number is invalid
 */
void system_process_signal(ProcessId process_id, int signum);

/**
 * @brief Suspends the execution of a process.
 *
 * @param process_id the process id
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process does not exist
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to signal the process is denied
 */
void system_process_suspend(ProcessId process_id);

/**
 * @brief Resumes the execution of a process.
 *
 * @param process_id the process id
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process does not exist
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to signal the process is denied
 */
void system_process_resume(ProcessId process_id);

/**
 * @brief Requests the termination of a process.
 *
 * @param process_id the process id
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process does not exist
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to signal the process is denied
 */
void system_process_terminate(ProcessId process_id);

/**
 * @brief Forcibly terminates a process.
 *
 * @param process_id the process id
 *
 * @exception PROCESS_NOT_FOUND_ERROR if the process does not exist
 * @exception PROCESS_ACCESS_DENIED_ERROR if permission to signal the process is denied
 */
void system_process_kill(ProcessId process_id);

/**
 * @brief Represents a thread identifier.
 */
typedef intmax ThreadId;

/**
 * @brief Thread error constants.
 */
extern const Error THREAD_CREATION_ERROR;
extern const Error THREAD_NOT_FOUND_ERROR;
extern const Error THREAD_ILLEGAL_STATE_ERROR;
extern const Error THREAD_DEADLOCK_ERROR;

/**
 * @brief Creates a thread.
 *
 * @param routine the routine executed by the thread
 * @param ... the routine argument (optional)
 *
 * @return the thread id, or -1 if creation fails
 *
 * @exception NULL_POINTER_ERROR if routine is null
 * @exception THREAD_CREATION_ERROR if the thread cannot be created
 */
#define system_thread_create(function, ...) system_thread_create_(function, __VA_OPT__(__VA_ARGS__,) nullptr)

#define system_thread_create_(function, argument, ...) system_thread_create(function, argument)

ThreadId (system_thread_create)(void* (*routine)(void*), void* argument);

/**
 * @brief Waits for a thread to terminate.
 *
 * @param thread_id the thread id
 *
 * @return the thread result, or nullptr if the operation fails
 *
 * @exception THREAD_NOT_FOUND_ERROR if the thread does not exist
 * @exception THREAD_ILLEGAL_STATE_ERROR if the thread is not joinable or is already being joined
 * @exception THREAD_DEADLOCK_ERROR if joining the thread would cause a deadlock
 */
void* system_thread_join(ThreadId thread_id);

/**
 * @brief Detaches a thread.
 *
 * @param thread_id the thread id
 *
 * @exception THREAD_NOT_FOUND_ERROR if the thread does not exist
 * @exception THREAD_ILLEGAL_STATE_ERROR if the thread is not joinable
 */
void system_thread_detach(ThreadId thread_id);

/**
 * @brief Requests cancellation of a thread.
 *
 * @param thread_id the thread id
 *
 * @exception THREAD_NOT_FOUND_ERROR if the thread does not exist
 */
void system_thread_interrupt(ThreadId thread_id);

/**
 * @brief Yields the execution of the current thread.
 */
void system_thread_yield(void);

/**
 * @brief Returns the current thread id.
 *
 * @return the current thread id
 */
ThreadId system_thread_current(void);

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
 * @exception PROCESS_EXECUTION_ERROR if the process cannot be executed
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

#endif
