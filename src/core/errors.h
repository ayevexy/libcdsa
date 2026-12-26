#ifndef LIBCDSA_ERRORS_H
#define LIBCDSA_ERRORS_H

/**
 * @file errors.h
 * @brief Error handling, validation, and assertion utilities.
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
extern const Error FORMATTING_ERROR;
extern const Error NUMBER_FORMAT_ERROR;
extern const Error INDEX_OUT_OF_BOUNDS_ERROR;
extern const Error NO_SUCH_ELEMENT_ERROR;
extern const Error ILLEGAL_ARGUMENT_ERROR;
extern const Error ILLEGAL_STATE_ERROR;
extern const Error ACCESS_DENIED_ERROR;
extern const Error TYPE_MISMATCH_ERROR;
extern const Error INTERRUPTED_ERROR;
extern const Error UNSUPPORTED_OPERATION_ERROR;
extern const Error CONCURRENT_MODIFICATION_ERROR;
extern const Error RESOURCE_UNAVAILABLE_ERROR;
extern const Error MEMORY_ALLOCATION_ERROR;
extern const Error INPUT_OUTPUT_ERROR;

/**
 * @brief Thread-local handler invoked when an error is not handled.
 *
 * @return true to invoke the default error handler afterward; false otherwise
 */
extern thread_local bool (*uncaught_error_handler)(void);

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

/**
 * @brief Requires a pointer to be not null.
 *
 * Sets NULL_POINTER_ERROR if the specified pointer is null.
 *
 * @param pointer the pointer to validate
 *
 * @return true if the requirement is violated, false otherwise
 */
#define require_non_null(pointer) \
    require((pointer) != nullptr, NULL_POINTER_ERROR, "'"#pointer"'"" must not be null")

/**
 * @brief Requires a number to be positive.
 *
 * Sets ILLEGAL_ARGUMENT_ERROR if the value is not greater than zero.
 *
 * @param value the number to validate
 *
 * @return true if the requirement is violated, false otherwise
 */
#define require_positive(value) \
    require((value) > 0, ILLEGAL_ARGUMENT_ERROR, "'" #value "' must be greater than zero")

/**
 * @brief Requires a number to be non-negative.
 *
 * Sets ILLEGAL_ARGUMENT_ERROR if the value is negative.
 *
 * @param value the number to validate
 *
 * @return true if the requirement is violated, false otherwise
 */
#define require_non_negative(value) \
    require((value) >= 0, ILLEGAL_ARGUMENT_ERROR, "'" #value "' must be non-negative")

/**
 * @brief Requires a number to be within an inclusive range.
 *
 * Sets ILLEGAL_ARGUMENT_ERROR if the value is outside the range.
 *
 * @param value the number to validate
 * @param min the minimum allowed value
 * @param max the maximum allowed value
 *
 * @return true if the requirement is violated, false otherwise
 */
#define require_in_range(value, min, max) \
    require((value) >= (min) && (value) <= (max), ILLEGAL_ARGUMENT_ERROR, "'" #value "' must be between '" #min "' and '" #max "'")

/**
 * @brief Requires an index to be within bounds.
 *
 * Sets INDEX_OUT_OF_BOUNDS_ERROR if the index is negative or greater
 * than or equal to the size.
 *
 * @param index the index to validate
 * @param size the collection size
 *
 * @return true if the requirement is violated, false otherwise
 */
#define require_in_bounds(index, size) \
    require((index) >= 0 && (index) < (size), INDEX_OUT_OF_BOUNDS_ERROR, "'" #index "' out of bounds for '" #size "'")

/**
 * @brief Checks a condition and sets an error if it is not satisfied.
 *
 * @warning This macro is intended for implementing and extending the
 * `require_*` constraint macros, not for direct use.
 *
 * @param condition the condition that must be true
 * @param error the error to set if the condition is false
 * @param ... the error message and optional arguments
 *
 * @return true if the requirement is violated, false otherwise.
 */
#define require(condition, error, ...) \
    (!(condition) ? set_error(error, __VA_ARGS__), true : false)

/**
 * @brief Checks a condition and aborts execution if it evaluates to false.
 *
 * @param expression expression to evaluate
 * @param ... optional message and format arguments
 */
#define assert_condition(expression, ...) \
    assert_internal(expression, "assertion failed: "#expression __VA_OPT__(" "__VA_ARGS__))

/**
 * @brief Checks an invariant and aborts execution if it is violated.
 *
 * @param expression expression to evaluate
 * @param ... optional message and format arguments
 */
#define assert_invariant(expression, ...) \
    assert_internal(expression, "invariant failed: "#expression __VA_OPT__(" "__VA_ARGS__))

/**
 * @brief Checks a function precondition and aborts execution if it is not satisfied.
 *
 * @param expression expression to evaluate
 * @param ... optional message and format arguments
 */
#define assert_precondition(expression, ...) \
    assert_internal(expression, "precondition failed: "#expression __VA_OPT__(" "__VA_ARGS__))

/**
 * @brief Checks a function postcondition and aborts execution if it is not satisfied.
 *
 * @param expression expression to evaluate
 * @param ... optional message and format arguments
 */
#define assert_postcondition(expression, ...) \
    assert_internal(expression, "postcondition failed: "#expression __VA_OPT__(" "__VA_ARGS__))

/**
 * @brief Marks an unreachable section of code and aborts execution if reached.
 */
#define assert_unreachable() \
    assert_internal(false, "unreachable code reached")

/*--------------------------------------------------------------------------------------------------------*/

#ifndef NDEBUG
    #define assert_internal(expression, message, ...) \
        ((expression) ? (void) 0 : set_error(ASSERTION_ERROR, message __VA_OPT__(,) __VA_ARGS__))
#else
    #define assert_internal(expression, message, ...) ((void) 0)
#endif

#define ERROR_(name, description, ...) (&(struct Error) { .na##me = name, .descrip##tion = description })

void isolate_error(void);

Error capture_error(void);

#define set_error_(error, message, ...) set_error(error, __FILE__, __LINE__, __func__, message __VA_OPT__(, ) __VA_ARGS__)

void (set_error)(Error error, const char* source, int line, const char* location, const char* format, ...);

#endif