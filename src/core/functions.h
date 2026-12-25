#ifndef LIBCDSA_FUNCTIONS_H
#define LIBCDSA_FUNCTIONS_H

/**
 * @file functions.h
 * @brief Generic function pointer types for functional-style operations.
 */

/** @brief Function that performs an action without arguments or a return value. */
typedef void (*Procedure)(void);

/** @brief Function that consumes a value. */
typedef void (*Consumer)(void* value);

/** @brief Function that consumes two values. */
typedef void (*BiConsumer)(void* first, void* second);

/** @brief Function that produces a value without arguments. */
typedef void* (*Supplier)(void);

/** @brief Function that evaluates a value and returns a boolean result. */
typedef bool (*Predicate)(const void* value);

/** @brief Function that transforms a value and returns the result. */
typedef void* (*Operator)(void* value);

/** @brief Function that transforms two values and returns the result. */
typedef void* (*BiOperator)(void* first, void* second);

/** @brief Function that compares two values and returns a negative, zero, or positive result. */
typedef int (*Comparator)(const void* first, const void* second);

#endif