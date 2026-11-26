#ifndef LIBCDSA_ERRORS_H
#define LIBCDSA_ERRORS_H

/**
 * @file errors.h
 * @brief Error handling mechanism.
 */

/**
 * @brief Represents an error.
 */
typedef struct Error {
    const char* const name;
    const char* const description;
} * Error;

/**
 * @brief Creates an error with the specified name and description.
 *
 * @param name the error name
 * @param description the error description (optional)
 */
#define ERROR(name, ...) ERROR_(name, __VA_OPT__(__VA_ARGS__,) nullptr)

/** @brief Constant expression defining the absence of an error. */
constexpr Error NO_ERROR = nullptr;

/**
 * @brief Special errors constants reserved for internal runtime operations.
 */
extern const Error INTERNAL_ERROR; /* Reserved for internal use; cannot be raised or handled directly */
extern const Error ASSERTION_ERROR; /* Calls abort() instead of exit() */

/**
 * @brief Common runtime error constants.
 */
extern const Error NULL_POINTER_ERROR;
extern const Error ARITHMETIC_ERROR;
extern const Error NUMBER_FORMAT_ERROR;
extern const Error INDEX_OUT_OF_BOUNDS_ERROR;
extern const Error NO_SUCH_ELEMENT_ERROR;
extern const Error ILLEGAL_ARGUMENT_ERROR;
extern const Error ILLEGAL_STATE_ERROR;
extern const Error TYPE_MISMATCH_ERROR;
extern const Error UNSUPPORTED_OPERATION_ERROR;
extern const Error CONCURRENT_MODIFICATION_ERROR;
extern const Error MEMORY_ALLOCATION_ERROR;
extern const Error INPUT_OUTPUT_ERROR;

/**
 * @brief Retrieves the last captured error.
 *
 * @return the error object
 */
Error error_get(void);

/**
 * @brief Retrieves the error message of the last captured error.
 *
 * @return error message
 */
const char* error_message(void);

/**
 * @brief Retrieves the error description of the last captured error.
 *
 * @return error description
 */
const char* error_description(void);

/**
 * @brief Prints the last captured error and its location.
 */
void error_print(void);

/**
 * @brief Executes an expression while isolating and capturing any raised error.
 *
 * This macro clears the current error state, evaluates the given expression,
 * and captures any error raised during its execution.
 *
 * @param expression expression to be evaluated, must be a single function call (could assign to a variable)
 *
 * @return the captured Error
 */
#define attempt(expression) (isolate_error(), (expression), capture_error())

/**
 * @brief Declares a struct variable containing an arbitrary type value and an Error.
 *
 * @param T value type
 */
#define Result(T) struct { T value; Error error; }

/**
 * @brief Executes an expression while isolating and capturing any raised error
 * then returns the expression value alongside the captured error in a tuple.
 *
 * @param expression expression to be evaluated, must be a single function call
 *
 * @return the expression value and the captured error in a tuple
 */
#define try(expression) { (isolate_error(), (expression)), capture_error() }

/**
 * @brief Raises an error. If unhandled, prints an error message to `stderr`
 * and terminates program execution.
 *
 * @param error the error code to raise
 * @param ... optional format string and corresponding arguments
 *
 * @exception INTERNAL_ERROR if the error message exceeds the error context buffer capacity (512 bytes)
 *
 * @note Errors can be handled using the `attempt()` macro.
 */
#define set_error(error, ...) set_error_(error, __VA_OPT__(__VA_ARGS__,) "")

/*-------------------------------------------------------------------------------------------------------------------------*/

#define ERROR_(name, description, ...) (&(struct Error) { .na##me = name, .descrip##tion = description })

void isolate_error(void);

Error capture_error(void);

#define set_error_(error, message, ...) set_error(error, __FILE__, __LINE__, __func__, message __VA_OPT__(, ) __VA_ARGS__)

void (set_error)(Error error, const char* source, int line, const char* location, const char* format, ...);

#endif