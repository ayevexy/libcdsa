#ifndef LIBCDSA_ALLOCATORS_H
#define LIBCDSA_ALLOCATORS_H

/**
 * @file allocators.h
 * @brief Custom memory allocators.
 */

#include "core/types.h"

typedef struct Allocator Allocator;

/**
 * @brief Represents a Memory Arena.
 */
typedef struct MemoryArena MemoryArena;

/**
 * @brief Creates a new memory arena.
 *
 * @param capacity the initial capacity
 *
 * @return the newly created arena
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if capacity is zero
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
MemoryArena* memory_arena_new(bytes capacity);

/**-
 * @brief Destroys a memory arena and releases all memory allocated by it.
 *
 * @param arena_pointer pointer to an Arena*
 *
 * @exception NULL_POINTER_ERROR if arena_pointer or *arena_pointer is null
 *
 * @post *arena_pointer == null
 */
void memory_arena_destroy(MemoryArena** arena_pointer);

/**
 * @brief Allocates memory from an arena.
 *
 * @param arena the arena
 * @param size the size
 *
 * @return a pointer to the allocated block
 *
 * @exception NULL_POINTER_ERROR if arena is null
 * @exception MEMORY_ALLOCATION_ERROR if the arena does not have enough capacity
 */
void* memory_arena_alloc(MemoryArena* arena, bytes size);

/**
 * @brief Allocates memory from an arena.
 *
 * @param arena the arena
 * @param size the size
 *
 * @return a pointer to the allocated block, or nullptr on failure
 *
 * @exception NULL_POINTER_ERROR if arena is null
 */
void* memory_arena_try_alloc(MemoryArena* arena, bytes size);

/**
 * @brief Resets an arena.
 *
 * @param arena the arena
 *
 * @exception NULL_POINTER_ERROR if arena is null
 */
void memory_arena_reset(MemoryArena* arena);

/**
 * @brief Returns the arena as an allocator.
 *
 * @param arena the arena
 *
 * @return the arena
 *
 * @exception NULL_POINTER_ERROR if arena is null
 */
Allocator* memory_arena_as_allocator(MemoryArena* arena);

/**
 * @brief Represents a Memory Pool.
 */
typedef struct MemoryPool MemoryPool;

/**
 * @brief Creates a new memory pool.
 *
 * @param block_size the block size
 * @param capacity the capacity (number of blocks)
 *
 * @return the newly created memory pool
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if capacity or block_size is zero
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
MemoryPool* memory_pool_new(uintsize capacity, bytes block_size);

/**-
 * @brief Destroys a memory pool and releases all memory allocated by it.
 *
 * @param pool_pointer pointer to an MemoryPool*
 *
 * @exception NULL_POINTER_ERROR if pool_pointer or *pool_pointer is null
 *
 * @post *pool_pointer == null
 */
void memory_pool_destroy(MemoryPool** pool_pointer);

/**
 * @brief Allocates a block from the pool.
 *
 * @param pool the memory pool
 *
 * @return a pointer to the allocated block
 *
 * @exception NULL_POINTER_ERROR if pool is null
 * @exception MEMORY_ALLOCATION_ERROR if the memory pool does not have enough capacity
 */
void* memory_pool_alloc(MemoryPool* pool);

/**
 * @brief Allocates a block from the pool.
 *
 * @param pool the memory pool
 *
 * @return a pointer to the allocated block, or nullptr on failure
 *
 * @exception NULL_POINTER_ERROR if pool is null
 */
void* memory_pool_try_alloc(MemoryPool* pool);

/**
 * @brief Returns a block to the pool.
 *
 * @param pool the memory pool
 * @param pointer a block previously allocated from the pool
 *
 * @exception NULL_POINTER_ERROR if pool or pointer is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the pointer does not belong to the pool
 */
void memory_pool_dealloc(MemoryPool* pool, void* pointer);

/**
 * @brief Returns the memory pool as an allocator.
 *
 * @param pool the memory pool
 *
 * @return the memory pool
 *
 * @exception NULL_POINTER_ERROR if pool is null
 */
Allocator* memory_pool_as_allocator(MemoryPool* pool);

/**
 * @brief Represents a Memory Stack.
 */
typedef struct MemoryStack MemoryStack;

/**
 * @brief Creates a new memory stack.
 *
 * @param capacity the initial capacity
 *
 * @return the newly created stack
 *
 * @exception ILLEGAL_ARGUMENT_ERROR if capacity is zero
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
MemoryStack* memory_stack_new(bytes capacity);

/**
 * @brief Destroys a memory stack and releases all memory allocated by it.
 *
 * @param stack_pointer pointer to a MemoryStack*
 *
 * @exception NULL_POINTER_ERROR if stack_pointer or *stack_pointer is null
 *
 * @post *stack_pointer == null
 */
void memory_stack_destroy(MemoryStack** stack_pointer);

/**
 * @brief Allocates memory from a stack.
 *
 * @param stack the memory stack
 * @param size the size
 *
 * @return a pointer to the allocated block
 *
 * @exception NULL_POINTER_ERROR if stack is null
 * @exception MEMORY_ALLOCATION_ERROR if the stack does not have enough capacity
 */
void* memory_stack_alloc(MemoryStack* stack, bytes size);

/**
 * @brief Allocates memory from a stack.
 *
 * @param stack the memory stack
 * @param size the size
 *
 * @return a pointer to the allocated block, or nullptr on failure
 *
 * @exception NULL_POINTER_ERROR if stack is null
 */
void* memory_stack_try_alloc(MemoryStack* stack, bytes size);

/**
 * @brief Releases the most recently allocated block.
 *
 * @param stack the memory stack
 * @param pointer the most recently allocated block
 *
 * @exception NULL_POINTER_ERROR if stack or pointer is null
 * @exception ILLEGAL_ARGUMENT_ERROR if pointer is not the most recently allocated block
 */
void memory_stack_dealloc(MemoryStack* stack, void* pointer);

/**
 * @brief Resets a stack, releasing all allocated blocks.
 *
 * @param stack the memory stack
 *
 * @exception NULL_POINTER_ERROR if stack is null
 */
void memory_stack_reset(MemoryStack* stack);

/**
 * @brief Returns the memory stack as an allocator.
 *
 * @param stack the memory stack
 *
 * @return the memory stack
 *
 * @exception NULL_POINTER_ERROR if stack is null
 */
Allocator* memory_stack_as_allocator(MemoryStack* stack);

#endif