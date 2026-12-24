#include "core/errors.h"

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static constexpr int MAX_ERROR_MESSAGE_LENGTH = 512;

typedef struct {
    Error error;
    char message[MAX_ERROR_MESSAGE_LENGTH];
    int scope;
    bool abort;
} ErrorContext;

static thread_local ErrorContext error_context = { .abort = true };

thread_local bool (*uncaught_error_handler)(void);

const Error INTERNAL_ERROR                = ERROR("INTERNAL_ERROR", "an internal error occurred in the runtime");
const Error ASSERTION_ERROR               = ERROR("ASSERTION_ERROR", "an assertion failed");
const Error NULL_POINTER_ERROR            = ERROR("NULL_POINTER_ERROR", "a null pointer was provided");
const Error ARITHMETIC_ERROR              = ERROR("ARITHMETIC_ERROR", "an arithmetic operation could not be completed");
const Error FORMATTING_ERROR              = ERROR("FORMATTING_ERROR", "a formatting operation failed");
const Error NUMBER_FORMAT_ERROR           = ERROR("NUMBER_FORMAT_ERROR", "the string does not represent a valid number");
const Error INDEX_OUT_OF_BOUNDS_ERROR     = ERROR("INDEX_OUT_OF_BOUNDS_ERROR", "an index is outside the valid range");
const Error NO_SUCH_ELEMENT_ERROR         = ERROR("NO_SUCH_ELEMENT_ERROR", "the requested element does not exist");
const Error ILLEGAL_ARGUMENT_ERROR        = ERROR("ILLEGAL_ARGUMENT_ERROR", "an invalid argument was provided");
const Error ACCESS_DENIED_ERROR           = ERROR("ACCESS_DENIED_ERROR", "an operation was denied due to insufficient permissions");
const Error ILLEGAL_STATE_ERROR           = ERROR("ILLEGAL_STATE_ERROR", "an operation was attempted in an invalid state");
const Error TYPE_MISMATCH_ERROR           = ERROR("TYPE_MISMATCH_ERROR", "the actual type does not match the expected type");
const Error INTERRUPTED_ERROR             = ERROR("INTERRUPTED_ERROR", "an operation was interrupted before completion");
const Error UNSUPPORTED_OPERATION_ERROR   = ERROR("UNSUPPORTED_OPERATION_ERROR", "the requested operation is not supported");
const Error CONCURRENT_MODIFICATION_ERROR = ERROR("CONCURRENT_MODIFICATION_ERROR", "a collection was modified while it was being iterated");
const Error RESOURCE_UNAVAILABLE_ERROR    = ERROR("RESOURCE_UNAVAILABLE_ERROR", "the requested resource is unavailable");
const Error MEMORY_ALLOCATION_ERROR       = ERROR("MEMORY_ALLOCATION_ERROR", "a memory allocation operation failed");
const Error INPUT_OUTPUT_ERROR            = ERROR("INPUT_OUTPUT_ERROR", "an input/output operation failed");

static void throw_internal_error(const char* source, int line, const char* location, const char* format, ...);

Error error_get(void) {
    return error_context.error;
}

const char* error_message(void) {
    return error_context.message;
}

const char* error_description(void) {
    const char* separator = strchr(error_context.message, ':');

    return separator ? separator + 2 : "no error description available";
}

void error_print(void) {
    if (error_context.message[0] == '\0') return;

    const int location_offset = strlen(error_context.message) + 1;

    fprintf(stderr, "%s%s", error_context.message, error_context.message + location_offset);
}

void isolate_error(void) {
    error_context.error = NO_ERROR;
    error_context.message[0] = '\0';

    error_context.scope++;
    error_context.abort = false;
}

Error capture_error(void) {
    if (error_context.scope <= 0) {
        throw_internal_error(__FILE__, __LINE__, __func__, "error context scope corrupted");
    }
    error_context.scope--;
    error_context.abort = true;

    return error_context.error;
}

void (set_error)(Error error, const char* source, int line, const char* location, const char* format, ...) {
    if (error == NO_ERROR || error == INTERNAL_ERROR) {
       return;
    }

    char message[MAX_ERROR_MESSAGE_LENGTH];

    int length = snprintf(message, MAX_ERROR_MESSAGE_LENGTH, "%s: ", error->name);

    if (length < 0 || length >= MAX_ERROR_MESSAGE_LENGTH) {
        throw_internal_error(__FILE__, __LINE__, __func__, "message length exceeds error context buffer capacity");
    }

    va_list parameters = {};
    va_start(parameters, format);

    format = format[0] != '\0' ? format : error->description ? error->description : "no additional details are available";

    length += vsnprintf(message + length, MAX_ERROR_MESSAGE_LENGTH - length, format, parameters);
    va_end(parameters);

    if (length < 0 || length >= MAX_ERROR_MESSAGE_LENGTH) {
        throw_internal_error(__FILE__, __LINE__, __func__, "message length exceeds error context buffer capacity");
    }

    for (const char* path = source; *path; path++)
        if (*path == '/' || *path == '\\') source = path + 1;

    const int location_offset = length + 1;
    length += snprintf(message + location_offset, MAX_ERROR_MESSAGE_LENGTH - location_offset, "\n\traised at: %s:%d %s()\n", source, line, location);

    length += 1;
    if (length < 0 || length >= MAX_ERROR_MESSAGE_LENGTH) {
        throw_internal_error(__FILE__, __LINE__, __func__, "message length exceeds error context buffer capacity");
    }

    error_context.error = error;
    memcpy(error_context.message, message, length + 1);

    if (error_context.error && error_context.abort && error_context.scope == 0) {
        if (uncaught_error_handler && !uncaught_error_handler()) {
            return;
        }
        fprintf(stderr, "%s%s", error_context.message, error_context.message + location_offset);
        error_context.error == ASSERTION_ERROR ? abort() : exit(EXIT_FAILURE);
    }
}

[[noreturn]]
static void throw_internal_error(const char* source, int line, const char* location, const char* format, ...) {
    fprintf(stderr, "%s: ", INTERNAL_ERROR->name);

    va_list parameters = {};
    va_start(parameters, format);

    vfprintf(stderr, format, parameters);
    va_end(parameters);

    for (const char* path = source; *path; path++)
        if (*path == '/' || *path == '\\') source = path + 1;

    fprintf(stderr, "\n\tat: %s:%d %s()\n", source, line, location);

    fflush(stderr);
    abort();
}