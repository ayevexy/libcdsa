#include "util/allocators.h"

#include "core/errors.h"
#include "core/constraints.h"
#include "core/memory.h"

struct MemoryArena {
    Allocator self;
    bytes capacity;
    uintsize offset;
    alignas(max_align_t) byte buffer[];
};

static void* arena_alloc_callback(bytes size, void* arena) {
    return memory_arena_try_alloc(arena, size);
}

static void* arena_realloc_callback(void*, bytes, void*) {
    set_error(UNSUPPORTED_OPERATION_ERROR, "arenas do not support reallocation");
    return nullptr;
}

static void arena_dealloc_callback(void*, void*) {

}

static void arena_reset_callback(void* arena) {
    attempt(memory_arena_reset(arena));
}

MemoryArena* memory_arena_new(bytes capacity) {
    if (require_positive(capacity)) return nullptr;

    MemoryArena* arena = memory_try_alloc(sizeof(MemoryArena) + capacity);
    if (!arena) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for 'arena'");
        return nullptr;
    }
    arena->self = (Allocator) {
        .storage = arena,
        .alloc = arena_alloc_callback,
        .realloc = arena_realloc_callback,
        .dealloc = arena_dealloc_callback,
        .reset = arena_reset_callback
    };
    arena->capacity = capacity;
    arena->offset = 0;
    return arena;
}

void memory_arena_destroy(MemoryArena** arena_pointer) {
    if (require_non_null(arena_pointer)) return;
    if (require_non_null(*arena_pointer)) return;

    MemoryArena* arena = *arena_pointer;

    memory_dealloc(arena);
    *arena_pointer = nullptr;
}

void* memory_arena_alloc(MemoryArena* arena, bytes size) {
    void* block = memory_arena_try_alloc(arena, size);

    if (!block) {
        set_error(MEMORY_ALLOCATION_ERROR, "the requested memory block exceeds the arena capacity");
    }
    return block;
}

void* memory_arena_try_alloc(MemoryArena* arena, bytes size) {
    if (require_non_null(arena)) return nullptr;

    constexpr bytes alignment = alignof(max_align_t);
    const bytes padding = (-arena->offset) & (alignment - 1);
    const bytes remaining = arena->capacity - arena->offset;

    if (padding > remaining || size > remaining - padding) {
        return nullptr;
    }

    const bytes offset = arena->offset + padding;
    void* block = arena->buffer + offset;
    arena->offset = offset + size;

    return block;
}

void memory_arena_reset(MemoryArena* arena) {
    if (require_non_null(arena)) return;

    arena->offset = 0;
}

Allocator* memory_arena_as_allocator(MemoryArena* arena) {
    if (require_non_null(arena)) return nullptr;

    return &arena->self;
}

struct MemoryPool {
    Allocator self;
    uintsize capacity;
    bytes block_size;
    void* free_list;
    alignas(max_align_t) byte buffer[];
};

static void* memory_pool_alloc_callback(bytes, void* pool) {
    return memory_pool_try_alloc(pool);
}

static void* memory_pool_realloc_callback(void*, bytes, void*) {
    set_error(UNSUPPORTED_OPERATION_ERROR, "memory pools do not support reallocation");
    return nullptr;
}

static void memory_pool_dealloc_callback(void* pointer, void* pool) {
    attempt(memory_pool_dealloc(pool, pointer));
}

static void memory_pool_reset_callback(void*) {
    set_error(UNSUPPORTED_OPERATION_ERROR, "memory pools do not support reset");
}

static bytes align_block_size(bytes block_size) {
    constexpr bytes alignment = alignof(max_align_t);

    if (block_size < sizeof(void*)) {
        block_size = sizeof(void*);
    }
    if (block_size > SIZE_MAX - (alignment - 1)) {
        return 0;
    }
    return (block_size + alignment - 1) & ~(alignment - 1);
}

static bool contains(const MemoryPool* pool, const void* pointer) {
    const uintptr start = (uintptr) pool->buffer;
    const uintptr end = start + pool->block_size * pool->capacity;
    const uintptr address = (uintptr) pointer;

    return address >= start && address < end
           && (address - start) % pool->block_size == 0;
}

MemoryPool* memory_pool_new(uintsize capacity, bytes block_size) {
    if (require_positive(capacity)) return nullptr;
    if (require_positive(block_size)) return nullptr;

    block_size = align_block_size(block_size);

    if (block_size == 0 || block_size > SIZE_MAX / capacity) {
        set_error(MEMORY_ALLOCATION_ERROR, "the memory pool size exceeds the maximum allocation size");
        return nullptr;
    }

    const bytes buffer_size = capacity * block_size;

    if (buffer_size > SIZE_MAX - sizeof(MemoryPool)) {
        set_error(MEMORY_ALLOCATION_ERROR, "the memory pool size exceeds the maximum allocation size");
        return nullptr;
    }

    MemoryPool* pool = memory_try_alloc(sizeof(MemoryPool) + buffer_size);

    if (!pool) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for 'pool'");
        return nullptr;
    }

    pool->capacity = capacity;
    pool->block_size = block_size;
    pool->free_list = pool->buffer;

    for (uintsize i = 0; i < capacity - 1; i++) {
        uchar* current = pool->buffer + i * block_size;
        uchar* next = current + block_size;
        *(void**) current = next;
    }
    uchar* last = pool->buffer + (capacity - 1) * block_size;
    *(void**) last = nullptr;

    pool->self = (Allocator) {
        .storage = pool,
        .alloc = memory_pool_alloc_callback,
        .realloc = memory_pool_realloc_callback,
        .dealloc = memory_pool_dealloc_callback,
        .reset = memory_pool_reset_callback
    };
    return pool;
}

void memory_pool_destroy(MemoryPool** pool_pointer) {
    if (require_non_null(pool_pointer)) return;
    if (require_non_null(*pool_pointer)) return;

    MemoryPool* pool = *pool_pointer;

    memory_dealloc(pool);
    *pool_pointer = nullptr;
}

void* memory_pool_alloc(MemoryPool* pool) {
    void* block = memory_pool_try_alloc(pool);

    if (!block) {
        set_error(MEMORY_ALLOCATION_ERROR, "the memory pool is exhausted");
    }
    return block;
}

void* memory_pool_try_alloc(MemoryPool* pool) {
    if (require_non_null(pool)) return nullptr;

    if (!pool->free_list) {
        return nullptr;
    }

    void* block = pool->free_list;
    pool->free_list = *(void**) block;

    return block;
}

void memory_pool_dealloc(MemoryPool* pool, void* pointer) {
    if (require_non_null(pool)) return;
    if (require_non_null(pointer)) return;

    if (!contains(pool, pointer)) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "the pointer does not belong to the memory pool");
        return;
    }

    *(void**) pointer = pool->free_list;
    pool->free_list = pointer;
}

Allocator* memory_pool_as_allocator(MemoryPool* pool) {
    if (require_non_null(pool)) return nullptr;

    return &pool->self;
}

struct MemoryStack {
    Allocator self;
    bytes capacity;
    uintsize offset;
    void* top;
    alignas(max_align_t) byte buffer[];
};

typedef struct {
    uintsize previous_offset;
    void* previous_top;
} MemoryStackHeader;

static void* stack_alloc_callback(bytes size, void* stack) {
    return memory_stack_try_alloc(stack, size);
}

static void* stack_realloc_callback(void*, bytes, void*) {
    set_error(UNSUPPORTED_OPERATION_ERROR, "stacks do not support reallocation");
    return nullptr;
}

static void stack_dealloc_callback(void* pointer, void* stack) {
    attempt(memory_stack_dealloc(stack, pointer));
}

static void stack_reset_callback(void* stack) {
    memory_stack_reset(stack);
}

MemoryStack* memory_stack_new(bytes capacity) {
    if (require_positive(capacity)) return nullptr;

    MemoryStack* stack = memory_try_alloc(sizeof(MemoryStack) + capacity);
    if (!stack) {
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for 'stack'");
        return nullptr;
    }
    stack->self = (Allocator) {
        .storage = stack,
        .alloc = stack_alloc_callback,
        .realloc = stack_realloc_callback,
        .dealloc = stack_dealloc_callback,
        .reset = stack_reset_callback
    };
    stack->capacity = capacity;
    stack->offset = 0;
    stack->top = nullptr;
    return stack;
}

void memory_stack_destroy(MemoryStack** stack_pointer) {
    if (require_non_null(stack_pointer)) return;
    if (require_non_null(*stack_pointer)) return;

    MemoryStack* stack = *stack_pointer;

    memory_dealloc(stack);
    *stack_pointer = nullptr;
}

void* memory_stack_alloc(MemoryStack* stack, bytes size) {
    void* block = memory_stack_try_alloc(stack, size);

    if (!block) {
        set_error(MEMORY_ALLOCATION_ERROR, "the requested memory block exceeds the stack capacity");
    }
    return block;
}

void* memory_stack_try_alloc(MemoryStack* stack, bytes size) {
    if (require_non_null(stack)) return nullptr;

    if (stack->offset > stack->capacity) {
        return nullptr;
    }

    constexpr bytes alignment = alignof(max_align_t);
    constexpr bytes header_size = sizeof(MemoryStackHeader);
    const bytes remaining = stack->capacity - stack->offset;

    if (header_size > remaining) {
        return nullptr;
    }

    const bytes header_offset = stack->offset + header_size;
    const bytes padding = (-header_offset) & (alignment - 1);
    const bytes allocation_offset = header_offset + padding;

    if (padding > remaining - header_size || size > remaining - header_size - padding) {
        return nullptr;
    }

    MemoryStackHeader* header = (MemoryStackHeader*) (stack->buffer + allocation_offset - header_size);

    header->previous_offset = stack->offset;
    header->previous_top = stack->top;

    void* block = stack->buffer + allocation_offset;

    stack->offset = allocation_offset + size;
    stack->top = block;

    return block;
}

void memory_stack_dealloc(MemoryStack* stack, void* pointer) {
    if (require_non_null(stack)) return;
    if (require_non_null(pointer)) return;

    if (pointer != stack->top) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "pointer is not the most recently allocated block");
        return;
    }
    MemoryStackHeader header;
    memory_copy((byte*) pointer - sizeof(MemoryStackHeader), &header, sizeof(MemoryStackHeader));

    if (header.previous_offset >= stack->offset) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid allocation header");
        return;
    }
    stack->offset = header.previous_offset;
    stack->top = header.previous_top;
}

void memory_stack_reset(MemoryStack* stack) {
    if (require_non_null(stack)) return;

    stack->offset = 0;
    stack->top = nullptr;
}

Allocator* memory_stack_as_allocator(MemoryStack* stack) {
    if (require_non_null(stack)) return nullptr;

    return &stack->self;
}