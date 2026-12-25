#ifndef LIBCDSA_ARRAY_H
#define LIBCDSA_ARRAY_H

/**
 * @file array.h
 * @brief Array implementation.
 */

#include "core/types.h"
#include "core/macros.h"

/**
 * @brief Defines a heap allocated array of type T.
 *
 * This array store its size behind the first element.
 *
 * @param T the type
 */
#define Array(T) T*

/**
 * @brief Creates a new array with the specified length and type (filled with zeros).
 *
 * @param length the length
 * @param T the type
 *
 * @return a newly created array
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if length is negative
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define array_new(length, T) ((T*) array_create(length, sizeof(T), nullptr))

/**
 * @brief Creates a new array with the specified type and elements.
 *
 * @param T the type
 * @param ... elements
 *
 * @return a newly created array
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define array_of(T, ...) ((T*) array_create(count_args(__VA_ARGS__), sizeof(T), (T[]){__VA_ARGS__}))

/**
 * @brief Fills an array with the provided value.
 *
 * @param array the array
 * @param value the value
 */
#define array_fill(array, value) array_fill_(array, value, concat(fill_index_, __LINE__))

/**
 * @brief Retrieves an element of the array by its index (checking bounds).
 *
 * @param array the array
 * @param index the index
 *
 * @return the element
 *
 * @exception NULL_POINTER_ERROR if array is null
 * @exception INDEX_OUT_OF_BOUNDS_ERROR if index < 0 || index >= array.length
 */
#define array_get(array, index) (array_check_bounds(array, index) ? array[index] : (typeof(*array)){0})

/**
 * @brief Replaces the element at the specified position of the array (checking bounds).
 *
 * @param array the array
 * @param index the index
 * @param ... the new value
 *
 * @exception NULL_POINTER_ERROR if array is null
 * @exception INDEX_OUT_OF_BOUNDS_ERROR if index < 0 || index >= array.length
 */
#define array_set(array, index, ...) (array_check_bounds(array, index) ? (array[index] = __VA_ARGS__, (void) 0) : (void) 0)

/**
 * @brief Retrieves the length of the array.
 *
 * @param array the array
 *
 * @return the array length
 *
 * @exception NULL_POINTER_ERROR if array is null
 *
 * @warning this should only be called on arrays created by `array_new()` or `array_of()`, otherwise it's undefined behavior
 */
#define array_length(array) (array_length)(array)

/**
 * @brief Checks whether two arrays have equal byte representations.
 *
 * @param array the first array
 * @param other the second array
 *
 * @return true if the arrays have equal byte representations, false otherwise
 *
 * @exception NULL_POINTER_ERROR if array or other is null
 */
bool array_equals(const Array(void) array, const Array(void) other);

/**
 * @brief Creates a copy of an array.
 *
 * @param array the array to copy
 *
 * @return a newly allocated copy of the array
 *
 * @exception NULL_POINTER_ERROR if array is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 *
 * @warning this should only be called on arrays created by `array_new()` or `array_of()`, otherwise it's undefined behavior
 */
Array(void) array_copy(const Array(void) array);

/**
 * @brief Destroys a previously created array.
 *
 * @param array pointer to an Array(T)*
 *
 * @exception NULL_POINTER_ERROR if *array is null
 *
 * @post *array == nullptr
 *
 * @warning this should only be called on arrays created by `array_new()` or `array_of()`, otherwise it's undefined behavior
 */
#define array_destroy(array) ((array_destroy)(*array), *array = nullptr)

/**
 * @brief Destroys each array element using the provided destructor, then destroys the array.
 *
 * @param array pointer to the array
 * @param destruct function applied to each element
 *
 * @exception NULL_POINTER_ERROR if *array is null
 *
 * @post *array == nullptr
 *
 * @warning it should only be called on arrays created by `array_new()` or `array_of()`, otherwise it's undefined behavior
 */
#define array_obliterate(array, destruct) array_obliterate_(array, destruct)

/*------------------------------------------------------------------------------------------------*/

void* array_create(int, bytes, const void*);

#define array_fill_(array, value, index)                            \
    do {                                                            \
        for (int index = 0; index < array_length(array); index++)   \
            (array)[index] = (value);                               \
    } while (false)

bool array_check_bounds(const Array(void), int);

int (array_length)(const Array(void));

void (array_destroy)(Array(void));

#define array_obliterate_(array, destruct) do {         \
    for (int i = 0; i < array_length(*array); i++) {    \
        destruct(array[i]);                             \
    }                                                   \
    array_destroy(array);                               \
} while (false)

#endif
