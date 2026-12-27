# RELEASES

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## 🎉 [v1.0.0-beta.16]() — 2026-12-27

A release focused on expanding the Allocator, String, and File APIs, alongside structural changes, API refinements, improved error handling, and documentation updates.

### ✨ Features

- Introduced the `MemoryStack` allocator (`core/allocators.h`).
- Added non-throwing allocation operations for `MemoryArena` and `MemoryPool`:
  - `memory_arena_try_alloc()`.
  - `memory_pool_try_alloc()`.
- Added the `FORMATTING_ERROR` constant.
- Added `file_create_all()` to recursively create directories (Linux-only).
- Added `file_delete_all()` to recursively delete directory contents (Linux-only).
- Introduced file locking operations (`file_lock()`, `file_try_lock()`, and `file_unlock()`) (Linux-only).
- Introduced the `Procedure` function pointer type (`core/types.h`).
- Added character classification and conversion functions to the String API.
- Added `system_environment_contains()` to check whether an environment variable exists.

### ✏️ Changes

- Renamed `Operator` and `BiOperator` to `Function` and `BiFunction` (`core/types.h`).
- Updated callback declarations to use the new `Procedure` function pointer type.
- Changed `system_thread_create()` to use `Function` for thread routines.
- Merged `core/functions.h` and `core/limits.h` into `core/types.h`.
- Merged `core/constraints.h` and `core/assertions.h` into `core/errors.h`.

### 🪲 Bug Fixes

- Replaced POSIX `strncasecmp()` with a portable implementation in `string_compare_ignore_case()`.
- Changed `string_format()` to set `FORMATTING_ERROR` when formatting fails instead of silently ignoring failures.
- Improved error location reporting to avoid misleading output.
- Replaced `MEMORY_ALLOCATION_ERROR` with `RESOURCE_UNAVAILABLE_ERROR` in `system_thread_create()`.
- Updated Allocator deallocation functions to accept null pointers.

### 📚 Documentation

- Refined documentation across multiple APIs.

### ⚙️ Build
- Correctly applied compile and link options to their respective targets.
- Added pthread linkage and shared library versioning.
- Added the project license to CMake metadata.

## 🎉 [v1.0.0-beta.15]() — 2026-12-20

A major update redesigning and expanding the Process, Thread and File APIs.
This release also introduces the Inter-process Communication API with
pipes, named pipes, unix and network sockets, and shared memory regions.
Alongside there are several API refinements and breaking changes.

### ✨ Features

- Extended the Process and Thread APIs with:
  - Added `process_id_new()` to convert a native identifier into a process id.
  - Added `system_process_id()` to retrieve the native identifier of a process.
  - Added `system_thread_id()` to retrieve the library-assign identifier of a thread.
  - Added `system_process_equals()` and `system_thread_equals()` operations.
  - Added `system_process_exit_code()` operation.
- Extended the File API with:
  - `file_mem()` to create a file stream backed by RAM.
  - `file_descriptor()` to retrieve the underlying file descriptor (Linux-only).
  - `END_OF_STREAM` to represent the end of a file stream.
- Introduced the Inter-Process Communication API (`util/ipc.h`, Linux-only), featuring:
  - `Pipe`, `pipe_create()`, `pipe_read()`, `pipe_write()`, `pipe_close`, etc.
  - `NamedPipe`, `named_pipe_open()`, `named_pipe_create()`, `named_pipe_read()`, `named_pipe_write()`, `named_pipe_close`, etc.
  - `UnixSocket`, `unix_socket_create()`, `unix_socket_bind()`, `unix_socket_listen()`, `unix_socket_accept()`, `unix_socket_connect()`, etc.
  - `NetworkSocket`, `network_socket_create()`, `network_socket_bind()`, `network_socket_listen()`, `network_socket_accept()`, `network_socket_connect()`, etc.
  - `SharedMemory`, `shared_memory_create()`, `shared_memory_map()`, `shared_memory_flush()`, `shared_memory_close`, etc.
- Added `ACCESS_DENIED_ERROR`, `INTERRUPTED_ERROR` and `RESOURCE_UNAVAILABLE_ERROR` constants.
- Added missing limits for `intptr`, `intsize`, `intmax`, and unsigned counterparts (`core/limits.h`).
- Added `system_abort()` and `system_on_exit()` operations.
- Added custom uncaught error handling via `uncaught_error_handler` function pointer.

### ✏️ Changes
- Replaced variable-length arrays with fixed-size arrays.
- Redesigned the Process and Thread APIs:
  - Made `ProcessId` and `ThreadId` types opaque, also added null checks and dedicated destruction functions.
  - Removed custom Process and Thread error constants in favor of existing built-in errors.
  - Introduced the `ProcessOptions` structure to configure process creation.
  - Changed `system_process_create()` to accept a `ProcessOptions` parameter.
  - Introduced `system_process_start()` to replace the previous `system_process_create()` behavior.
  - Improved error messages across Process and Thread operations.
  - Added missing error handling for edge cases.
  - Removed `system_process_suspend()`, `system_process_resume()`, and `system_process_signal()`.
  - Changed `system_process_wait()` to return whether the process finished before the specified timeout.
- Redesigned the File API:
  - Renamed `File` to `FileStream`.
  - Removed some custom error constants in favor of existing built-in errors.
  - Moved directory creation to `file_create()` while `file_create_directory()` was removed.
  - Renamed `file_list_directory()` to `file_list()`.
  - Made `FileInfo` platform-independent, although `file_info()` remains Linux-specific.
  - Moved `file.h` from `util/` to `core/`.
  - Renamed `file_open_temporary()` to `file_temp()`.
- Renamed environment variables management functions (`core/system.h`).
- Enhanced error handling in the Synchronization API (`util/sync.h`):
  - Used the new `RESOURCE_UNAVAILABLE_ERROR` constant where appropriate.
  - Removed errors that cannot occur from the documentation.
  - Removed `SYNCHRONIZATION_ERROR` constant.
- Redesigned the Once Initialization API (`util/sync.h`):
  - Renamed `DEFINE_ONCE()` to `DECLARE_ONCE()`.
  - Made `Once` an opaque type.
  - Added `ONCE_INIT()` and `ONCE_DESTROY()` macros for state management.
  - Added null checks for the once state and callback in `initialize_once()`.
- Updated type aliases (`core/types.h`):
  - Renamed `isize` and `usize` to `intsize` and `uintsize` for consistency.
- Redesigned the System API input/output/error streams initialization, now all of them can set `INPUT_OUTPUT_ERROR`.

### 📚 Documentation
- Updated Process and Thread API usage examples in the README.
- Updated File API usage example in the README.

## 🎉 [v1.0.0-beta.14]() — 2026-11-29

A major update introducing a comprehensive Path API, expanding StringBuilder and System functionality, and improving error handling.
This release also adds UUID generation and Base64 encoding/decoding utilities, alongside several API refinements.

### ✨ Features
- Introduced the Path API (`util/file.h`), featuring:
  - New `Path` and `PathView` type aliases.
  - Path creation and referencing through `path_new()` and `path_ref()`.
  - Path information through `path_file_name()`, `path_extension()`, `path_parent()`, `path_root()` and `path_depth()`.
  - Path prefix and suffix checks through `path_starts_with()` and `path_ends_with()`.
  - Path property checks through `path_is_absolute()`, `path_is_relative()` and `path_is_root()`.
  - Path extension checks through `path_has_extension()`.
  - Path resolution through `path_resolve()` and `path_relativize()`.
  - Path normalization through `path_normalize()`.
  - Path comparison through `path_compare()` and `path_equals()`.
- Extended the StringBuilder API with:
  - `string_build_from()` to initialize a `StringBuilder` from a `String`.
  - `string_builder_length()`, `string_builder_capacity()` and `string_builder_data()` accessors.
  - `string_builder_is_empty()` and `string_builder_change_length()` operations.
  - `string_builder_replace()`, `string_builder_delete()` and `string_builder_ensure_capacity()` operations.
  - `string_builder_append_number()` and `string_builder_insert_number()` operations.
  - Support for `char` arguments in append and insert operations.
- Introduced UUID utilities (`util/uuid.h`).
- Introduced Base64 encoding and decoding utilities (`util/base64.h`).
- Added hash caching to `String`.
- Added `string_to_bool()` to convert strings to boolean values.
- Added `error_get()` to retrieve the last error that occurred.
- Added `intmax` and `uintmax` type aliases to `core/types.h`.
- Introduced `ProcessId` and `ThreadId` types in the System API.

### ✏️ Changes
- Updated File API functions to use `Path` and `PathView`.
- Updated System API string-taking functions to accept `StringView` arguments instead of `char*`.
- `string_view()` now supports `nullptr` literal arguments.
- Made `string_substring()` length parameter optional, defaulting to the remaining string length.
- Made `StringBuilder` opaque to hide its internal implementation.
- Updated `string_builder_new()` to accept an optional initial capacity.
- Removed the try-result construct.

### 🪲 Bug Fixes
- Eliminated unnecessary memory allocation in `string_ref()`.
- Fixed StringBuilder capacity expansion.
- Fixed a missing comma in the `string_destroy_10()` macro.
- Fixed error description initialization in the `ERROR()` macro.
- Fixed an off-by-one error in `set_error()` message length calculation.
- Corrected the Linux predefined macro check to use `__linux__`.

### 📚 Documentation
- Added Path API usage example in the README.
- Replaced `printf()` with `system_write()` in README examples.

### ⚙️ Build
- Enforced strict C23 conformance by rejecting variable-length arrays and variadic macro extensions via compiler options.

## 🎉 [v1.0.0-beta.13]() — 2026-11-22

A major update introducing a comprehensive Generic Math API, improving memory management across collections and strings,
and expanding collection configuration and callback capabilities.
This release also brings significant improvements to the testing infrastructure,
performance benchmarks, and overall project organization.

### ✨ Features
- Introduced the Generic Math API (`core/math.h`), featuring:
  - Mathematical constants, including `MATH_PI`, `MATH_E`, `MATH_TAU` and `MATH_SQRT1_2`.
  - Safe arithmetic through `add_exact()`, `sub_exact()`, `mul_exact()` and `div_exact()`.
  - Logarithmic, exponential and power operations through `pow()`, `log()`, `log2()`, `log10()`, `exp()` and related functions.
  - Trigonometric operations, including `sin()`, `cos()`, `tan()` and their inverse and hyperbolic variants. 
  - Angle conversion through `to_radians()` and `to_degrees()`. 
  - Statistical operations through `mean()`, `mean_of()`, `median()` and `median_of()`. 
  - Integer utilities through `gcd()`, `lcm()`, `factorial()`, `is_even()`, `is_odd()`, `is_prime()` and `is_power_of_two()`. 
  - Combinatorial operations through `combinations()` and `permutations()`.
  - Basic operations through `abs()`, `min()`, `max()`, `clamp()`, `sign()`, `mod()`, etc.
  - Rounding operations through `round()`, `floor()`, `ceil()` and `trunc()`.
  - Floating-point utilities through `is_nan()`, `is_infinite()`, `is_finite()`, `is_normal()`, `is_close()` and `lerp()`.
  - Floating-point percentage calculation through `percentage()`.
  - Floating-point manipulation through `copysign()`, `remainder()`, `fdim()`, `frexp()`, `fma()`, `ldexp()`, `scalb()`, `next_after()` and `next_toward()`.
  - Random number generation through `random()`, supporting custom random states and automatic time-based seeding.
- Introduced typed collection options macros, allowing collection options to be declared using the appropriate collection type.
- Added callbacks for C strings and primitive types to `collections/callbacks.h`.
- Added `array_obliterate()` to destroy an array and its elements using a callback.
- Added `string_builder_build()` to construct a `String` from a `StringBuilder` and release the builder.
- Added the `swap()` macro for swapping values (`core/macros.h`).
- Introduced typed limit aliases in `core/limits.h`.
- Added `schar`, `llong`, `ullong` and `ldouble` type aliases to `core/types.h`.
- Introduced `base.h` as an umbrella header for core functionality.
- Added `file_write_string_variadic()` to `util/file.h`.
- Added variadic versions of `string_format()` and `string_join()` to `core/string.h`.
- Added variadic counterparts for `system_write()`, `system_write_line()`, `system_write_error()` and `system_write_error_line()`.

### ✏️ Changes
- Collection API:
  - Removed custom allocator support from collections and their iterators.
- String API:
  - Made the String allocator thread-local.
  - Separated individual string destruction from bulk string destruction.
  - Moved the `StringBuilder` definition alongside the other string-related structures.
  - Removed `string_static()` and `string_local()` to ensure strict C23 conformance.
  - Moved string callbacks to `collections/callbacks.h`.
  - Allowed `string_view()` to accept a StringView argument.
- Error handling:
  - Added source file and line information to errors.
  - Made `set_error(NO_ERROR)` a no-op.
  - Expanded the error context buffer and introduced `INTERNAL_ERROR` when its capacity is exceeded.
  - Introduced `ASSERTION_ERROR` and integrated assertion failures into the error system.
  - Improved error documentation and handling behavior.
- Project structure:
  - Renamed `pointer.h` to `callbacks.h` and moved it from `core/` to `collections/`.
  - Moved `sequence.h` from `util/` to `collections/`.
  - Improved modularity by replacing unnecessary includes with forward declarations and removing unused includes.
  - Moved Optional function definitions from `core/optional.h` into `core/optional.c`.
- Removed `system_random()` from the System API.
- Improved error messages in the Sequence API.
- Simplified `require_non_null()` to accept a single pointer argument (`core/constraints.h`).
- Changed `array_destroy()` to no longer destroy string elements (`core/array.h`).

### 🪲 Bug Fixes
- Fixed missing pointer casts in `array_new()` and `array_of()` (`core/array.h`).
- Fixed capacity validation in `memory_arena_new()`.
- Fixed algorithm parameter validation in the `sort()` and `shuffle()` operations of ArrayList and LinkedList.
- Fixed missing cast in `delete()` of `core/memory.h`.

### 🧪 Testing
- Introduced reusable utilities for performance benchmarking.
- Added basic performance benchmarks at `test/perf/` for:
  - ArrayList
  - LinkedList
  - HashMap
  - TreeMap
  - HashSet
  - TreeSet
  - Deque
  - PriorityQueue
- Reorganized unit tests under `test/unit/`.
- Fixed memory leaks in `test_string_value_of()`.

### 📚 Documentation
- Updated the README to better reflect the project's current scope.
- Added a Strengths section to the README.
- Reorganized the Usage section and added labels to code examples.
- Updated README examples to use typed collection options macros.
- Improved the Getting Started section with clearer installation instructions.
- Updated README build instructions to use CMake presets.

### ⚙️ Build
- Added `CMakePresets.json` with predefined build configurations.
- Added the `BUILD_BENCHMARKS` CMake option to control benchmark compilation.
- Improved compiler portability by applying development compiler options only to supported compilers.
- Improved platform compatibility by conditionally linking the math library on Linux.
- Updated Unity Test Framework dependency to v2.7.0.
- Enforced strict compiler warnings across development targets.

---

## 🎉 [v1.0.0-beta.12]() — 2026-11-01

A major update introducing the Temporal API and assertions utility, alongside a significant restructuring of the project layout.

### ✨ Features
- Introduced the Temporal API (`util/temporal.h`), featuring:
  - `Date`, `Time` and `DateTime` types for representing dates, times, and date-times.
  - Object creation through `now()`, `of()`, and `parse()`.
  - Comparison operations through `is_after()`, `is_before()` and `is_equal()`.
  - Argument validation across all functions and explicit validation through `is_valid()`.
  - Arithmetic operations through `plus()`, `minus()`, and `difference()`.
  - Custom formatting through `format()`.
  - `TimeUnit`, `Month` and `WeekDay` enums.
  - Direct access through `year`, `month`, `day`, `hour`, `minute` and `second` fields.
  - Additional queries through `is_leap_year()`, `year_day()` and `week_day()`.
- Introduced the assertions utility (`core/assertions.h`), featuring:
  - Categorized assertions through `assert_condition()`, `assert_precondition()`, `assert_postcondition()`, `assert_invariant()` and `assert_unreachable()`.
  - Optional printf-style message and formatting arguments.
- Introduced the following operations to existing APIs:
  - Added `copy()` to `core/memory.h` to create heap-allocated copies of existing objects.
  - Added `string_local()` to `core/string.h` to allow creation of strings on the stack.

### ✏️ Changes
- Heavily restructured the project layout:
  - Moved all data structures to the new `collections/` module.
  - Removed `deque/`, `stack/`, `queue/` and `priority_queue/` directories, moving their content to the root of `collections/`.
  - Moved `iterator.h`, `collection.h`, `algorithms.h`, and `for_each.h` from `util/` to `collections/`.
  - Moved `functions.h` and `optional.h` from `util/` to `core/`.
  - Moved `file.h` and `sync.h` from `core/` to `util/`.
  - Enforced project-root-relative include paths consistently throughout the library.
- String API:
  - Made the `String` type opaque.
  - Reintroduced `StringView` to replace the previous `struct String` usage in function arguments.
  - Renamed `dispatch_string_type()` to `string_view()`; behavior remains the same.

### 🪲 Bug Fixes
- Fixed `MemoryArena` and `MemoryPool` propagating errors when used as allocators, since allocators aren't supposed to set errors.

### 📚 Documentation
- Added usage examples for `util/temporal.h` and `core/assertions.h` to the README.
- Added project banner to `libcdsa.h`.

---

## 🎉 [v1.0.0-beta.11.1]() — 2026-10-25

A minor update introducing the logging utility and fixing the `file_read_line()` bug.

### ✨ Features
- Introduced the logging utility (`util/logging.h`), featuring:
  - Lifecycle management: `logger_initialize()` and `logger_finalize()`.
  - Logging functions: `logger_trace()`, `logger_debug()`, `logger_info()`, `logger_warn()`, `logger_error()` and `logger_fatal()`.
  - Log-level filtering via `logger_change_level()`.
  - Output customization through `logger_options`.
  - Module identification and per-module logging control via the `LOG_MODULE` macro.
  - Configurable output to the console, a file or both.
  - Configurable timestamps, log levels, module names, source locations (file, line and function), colors and padding.
  - Thread-safe logging on Linux systems.

### 🪲 Bug Fixes
- Fixed `file_read_line()` not returning a `nullptr` at EOF (#3).

### 📚 Documentation
- Added a usage example for `util/logging.h` to the README.

---

## 🎉 [v1.0.0-beta.11]() — 2026-10-18

### ✨ Features
- Added the `deref()` operation (`core/memory.h`).
- Added the `<collection>_destructor()` operation to all collection types.
- Added the `string_hash()` operation (`core/string.h`).
- Added the `INPUT_OUTPUT_ERROR` error constant (`core/errors.h`).
- Added `iterator_element()`, `iterator_element_or_default()` and `iterator_size()` operations to `util/iterator.h`.
- Added the `of_nullable()`, `is_present()`, `is_empty()`, `get()`, `or_else()`, `if_present()`, `transform()`, and `keep_if()` operations to `util/optional.h`.

### ✏️ Changes
- Increased `count_args()` argument limit to 15 (`core/macros.h`).
- Enhanced the Iterator API:
  - Created source file for function definitions.
  - Added function arguments null checks.
  - `iterator_advance()` and `iterator_retreat()` now return the number of elements traversed and prevent `NO_SUCH_ELEMENT_ERROR`.
- Removed `util/pair.h` module.
- Renamed `string_<operation>_callback()` functions to `string_<operation>_generic()` in `core/string.h`.
- Added missing null checks and argument validation to `core/array.h`.

### 🪲 Bug Fixes
- Fixed memory leaks in `priority_queue.h` and `collection.h`:
  - Added missing `destruct()` call in `dequeue()` operation.
  - Added missing `iterator_destroy()` call in `collection_to_array()` operation.
- Prevented the possibility of a message buffer overflow by miscalculation in `set_error()` (`core/errors.h`).

### 🧪 Testing
- Improved readability of all unit tests.
- Corrected all relevant memory leaks in unit tests.
- Added missing test suite for the `util/iterator.h` module.

### ⚙️ Build
- Added sanitizer flags to compiler and link options in `CMakeLists.txt`.

---

## 🎉 [v1.0.0-beta.10]() — 2026-10-11

A major update enhancing the Errors API, simplifying set operations, expanding collection utilities, and extending constraints.

### ✨ Features
- Added an optional description field to `Error` and default descriptions to all built-in errors (`core/errors.h`).
- Added the `TYPE_MISMATCH_ERROR` and `NUMBER_FORMAT_ERROR` error constants.
- Added `require_positive()`, `require_non_negative()`, `require_in_range()` and `require_in_bounds()` constraint functions (`core/constraints.h`).
- Added the `require()` base macro for defining custom constraints (`core/constraints.h`).
- Added the missing `ushort` type alias (`core/types.h`).
- Added `collection_as()`, `collection_add()`, `collection_remove()`, `collection_clear()` and `collection_to_string()` operations (`util/collection.h`).
- Added string-to-number conversion functions (`core/string.h`).
- Added the `sequence_collect()` terminal operation (`util/sequence.h`).

### ✏️ Changes
- Redesigned the set operations API (`sets/sets.h`):
  - Removed the `SetView` abstraction.
  - Added a `result_set` parameter to all set operations.
  - Changed all set operations to return `result_set` directly.
- Merged `set/sets.h` into `set/set.h`.
- Split `set/sets.c` into `set/hash_set.c` and `set/tree_set.c`.

### 🪲 Bug Fixes
- Fixed `collection_equals()` to delegate equality comparisons to the underlying data structure.
- Added missing `map/map_entry.h` include to the `libcdsa.h` master header.

### 📚 Documentation
- Added missing `@file` documentation sections to header files.
- Added usage example for `constraints.h` to the README.
- Simplified the error-handling example in the README.

---

## 🎉 [v1.0.0-beta.9]() — 2026-10-04

A major update introducing the new Synchronization API, custom allocators, and improvements to the Errors API, along with other features, improvements, and bug fixes.

### ✨ Features
- Added support for custom errors through the new `ERROR()` macro:
  - Custom errors can be defined with `ERROR("ERROR_NAME")`.
  - Custom errors can be used anywhere a regular `Error` is accepted.
- Added the `error_print()` operation (`core/errors.h`).
- Added the `core/macros.h` module with common utility macros:
  - `concat()`, `stringify()`, and `count_args()`.
- Added the `util/allocators.h` module with the following functionalities:
  - `MemoryArena`, `memory_arena_new()`, `memory_arena_alloc()`, `memory_arena_reset()`, etc.
  - `MemoryPool`, `memory_pool_new()`, `memory_pool_alloc()`, `memory_pool_dealloc()`, etc.
- Added the `core/sync.h` module with the following functionalities:
  - `Lock`, `lock_new()`, `lock_lock()`, `lock_unlock()`, etc., providing simple lock and read-write locking mechanisms.
  - `Monitor`, `monitor_new()`, `monitor_wait()`, `monitor_notify()`, `monitor_notify_all()`, etc.
  - `Semaphore`, `semaphore_new()`, `semaphore_acquire()`, `semaphore_release()`, etc.
  - `Barrier`, `barrier_new()`, `barrier_wait()`, etc.
  - `DEFINE_ONCE()` and `initialize_once()` for thread-safe one-time initialization.
- Added the following missing functionalities to `core/system.h`:
  - `system_random()` to generate random numbers.
  - `system_process_current()` to get the current process ID.
  - `system_process_parent()` to get the parent process ID.
  - `system_thread_yield()` to yield execution of the current thread.
- Added the following operations to `core/memory.h`:
  - `ref()` to create stack-allocated objects and pair with `new()`.
  - `memory_copy()`, `memory_move()`, `memory_set()`, `memory_compare()`, and `memory_find()`.
- Added `array_fill()`, `array_equals()`, and `array_copy()` operations to `core/array.h`.
- Added the optional `string_destroy_all()` operation (`core/string.h`).

### ✏️ Changes
- Redesigned the error handling mechanism to decouple errors from their representation and allow extensibility (`core/errors.h`):
  - Made the `message` parameter of `set_error()` optional; when omitted, a default message is used.
  - Renamed `error_plain_message()` to `error_description()`.
  - Internalized `set_plain_error()` into `set_error()`.
  - Made `set_error()` track the function where the error occurred.
  - Removed the `ErrorCategory` enum.
  - Removed the `error_has_category()` operation.
  - Replaced `Error`'s underlying `uint16` representation with a struct containing the error name.
  - Defined `Error` as a pointer to the `Error` struct via `typedef`.
  - Replaced error enum constants with `const Error` variables.
  - Stored each error's string representation directly in the `Error` struct.
  - Removed `error_to_string()`, as the string representation is now directly available through `Error`.
- Replaced `string_memory_alloc()` and `string_memory_dealloc()` with `string_memory_allocator` (`core/string.h`).
- Merged `core/allocator.h` into `core/memory.h`.
- Moved `constraints.h` and `pointer.h` from `util/` to `core/`.
- Moved `map_entry.h` back to `map/`.
- Moved `sets.h` from `util/` to `set/`.

### 🪲 Bug Fixes
- Fixed a memory leak in `array_destroy()` when destroying arrays of `String`; previously, allocated string memory was not freed.

### 🧪 Testing
- Added the missing test suite for the `core/memory.h` module.

### 📚 Documentation
- Introduced the Synchronization and Allocators APIs in the README's features and usage sections.
- Updated the Error API usage example.

### ⚙️ Notes
- Some functionality is currently available only on Linux systems and may not be implemented on Windows in the future.

---

## 🎉 [v1.0.0-beta.8]() — 2026-09-20

A major update introducing the new System and File APIs, along with categorized error handling.

### ✨ Features
- Added the `system.h` module with the following functionalities:
  - `system_read...`/`system_write...` for convenience input/output operations.
  - `system_process_<operation>` for process management.
  - `system_thread_<operation>` for multithreading.
  - Other useful utilities (environment variables, platform info, time measure, etc.).
- Added the `file.h` module with the following functionalities:
  - File operations (`create`, `open`, `close`, `read`, `write`, `seek`, etc.).
  - Directory operations (`create_directory`, `list_directory`).
  - Path operations (`exists`, `info`, `move`, `delete`, etc.).
- Added `string_static()` to create static-storage strings (`string.h`).

### ✏️ Changes
- Redesigned the `errors.h` module to introduce error categories:
  - Renamed `Error` enum to `RuntimeError`; unrelated members were moved to appropriate enums in their respective modules.
  - Introduced the `ErrorCategory` enum.
  - `Error` is now an alias for `uint16`, where the upper 8 bits identify the category and the lower 8 bits identify the specific error value.
  - `NO_ERROR` is now a `constexpr` variable; its value remains unchanged.
  - Removed the `UNKNOWN_ERROR` enum constant because it represents the result of mapping an unknown error code, not a settable error code.
  - Introduced the `ERROR_BASE()` macro to associate an error enum with a category.
  - Added `error_has_category()` operation to check whether an error belongs to a specific category.
- `string_ref()` now creates an allocated string (`string.h`).

### 📚 Documentation
- Introduce the System and File APIs in features and usage sections of README.

### ⚙️ Notes
- Some functionality is currently available only on Linux systems and may not be implemented on Windows in the future.

---

## 🎉 [v1.0.0-beta.7.1]() — 2026-09-06

A small update to add missing operations to the Sequence API and fix some bugs.

### ✨ Features
- Added `of()`, `empty()`, `generate()`, `iterate()` and `close()` operations to `util/sequence.h`.

### 🪲 Bug Fixes
- Prevent use-after-free in sequence processing (`util/sequence.h`).
- `string_ref()` macro no longer needs the inclusion of the `<string.h>` libc header.

---

## 🎉 [v1.0.0-beta.7]() — 2026-07-05

This update enhances the encapsulation of some modules, redesign the memory system and introduces the new Sequence API.

### ✨ Features
- Added `memory_try_alloc()` and `memory_try_realloc()` to `core/memory.h`.
- Added the memory allocator abstraction and the global memory allocator (`core/allocator.h`, `core/memory.h`).
- Added optioned type aliases for c types (`core/types.h`).
- Added the new Sequence API (`util/sequence.h`):
  - Creation: `sequence_from()`.
  - Operations: `filter()`, `map()`, `peek()`, etc.
  - Terminal Operations: `count()`, `to_array()`, `reduce()`, etc.

### ✏️ Changes
- Moved function definitions from `sets.h`, `collection.h`, `array.h`, and `memory.h` to their respective new source files.
- Replace all `malloc()`, `realloc()` and `free()`calls to `memory_try_alloc()`, `memory_try_realloc()` and `memory_dealloc()`.
- Simplified dispatcher abstraction macros (`list/list.h`, `map/map.h`, `set/set.h`).

### 📚 Documentation
- Correct `delete()` description (`core/memory.h`).
- Introduce the Sequence API in features and usage section of README.
- Add missing example of set operations in usage section of README.

---

## 🎉 [v1.0.0-beta.6]() — 2026-06-28

This update enhances the library project structure and introduces compile-time dispatch abstractions for collections.

### ✨ Features
- Added `malloc()`, `realloc()` and `free()` safe wrappers to `core/memory.h`.
- Added `type` field to `Collection` to allow safe casts to the underlying data structure.
- Added `array_get()` and `array_set()` operations to allow safe index access in `core/array.h`.
- Added compile-time dispatch support through function macros to the following data structures:
  - `ArrayList` and `LinkedList` in `list/list.h`.
  - `HashMap` and `TreeMap` in `map/map.h`.
  - `HashSet` and `TreeSet` in `set/set.h`.

### ✏️ Changes
- Replaced `set_memory_alloc()` and `set_memory_dealloc()` function pointers by `malloc()` and `free()`.
- Added function version of `delete()` to allow usage as function pointer.
- Rename `raw_new()` to `(new)()` to avoid usage.
- Moved pointer functions from `util/functions.h` to `util/pointer.h`.
- Renamed the `memory_dealloc` field in `Iterator` to `destroy`.
- Redesigned array initialization (`core/array.h`):
    - `array_new()` no longer accepts `...` as argument.
    - Moved initialization to the new `array_of()` function.
- Moved the following core utilities to the new `core/` module:
  - `errors.h`
  - `string.h`
  - `memory.h`
  - `array.h`
  - `version.h`
- Moved `map_entry.h` to the `util/` module.
- Changed `set` prefix to `sets` in `util/sets.h` to avoid confusion with `set/set.h`.

### 🪲 Bug Fixes
- Added missing `const` qualifier in `string_ref()` implementation.

### 📚 Documentation
- Add compile-time dispatch of collections to README feature section.
- Improve usage examples in README.

---

## 🎉 [v1.0.0-beta.5]() — 2026-06-07

This update polish the String API and improve its compatibility with the existing library containers.
Also adds the StringBuilder to the String API.

### ✨ Features
- Added the `StringBuilder` type to the String API in `util/string.h`. Currently, with the following operations:
  - `new()`, `append()`, `insert()`, `to_string()`, and `destroy()`.
- The `string_destroy()` operation now can take up to 10 arguments to reduce multiple calls.
- Added `string_data()` operation to retrieve the data of a string.
- Added callback wrappers for common `String` operations to be used in containers:
    - `string_hash_callback()`,
    - `string_equals_callback()`,
    - `string_compare_callback()`,
    - `string_destroy_callback()`,
    - `string_to_string_callback()`.

### ✏️ Changes
- The `String` type is now a pointer typedef instead of a raw struct; redesigned the underlying struct.
- Removed `StringView` type; now all functions that previously returned a string view now returns an allocated string.
- The redesigned `String` type now can reference both owning and non-owning data.
- Replace `string_view()` by `string_ref()` to create strings that reference existing data.
- Now `string_format()` accept a `String` instead of a `char*`.
- Removed all leading underscores from all identifiers to accomplish the C standard.
- The `String` type is now truly immutable through `const` modifier.
- All `to_string()` functions now returns a `String` instead of writing to an external buffer.
- Renamed `new()` function to `raw_new()` in `util/memory.h`.

### 🪲 Bug Fixes
- Correct `to_string()` separator calculation logic in `set/hash_set.h`.

---

## 🎉 [v1.0.0-beta.4.1]() — 2026-05-17

### ✨ Features
- Added `collection_to_array()` operation to `util/collection.h`.
- Added `string_length()` operation to `util/string.h`.

### ✏️ Changes
- `string_join()` macro now can take up to 20 arguments, previously it was 10.
- Renamed `sets_memory_alloc()` and `sets_memory_dealloc` dropping the extra `(s)`.
- `string_view()` macro no longer accepts arguments of type `char`.

---

## 🎉 [v1.0.0-beta.4]() — 2026-05-10

### ✨ Features
- Introduce an abstraction layer through the String API allowing interoperability with any type of string.
- Introduce the new Array API in `util/array.h`.
- Core operations: `array_new()`, `array_length()`, `array_destroy()`, read-write like normal c-arrays.

### ✏️ Changes
- The String API was redesigned again, now it has only two distinct types: `String` and `StringView`.
- Most string operations now can take any type of string (literals, arrays, `String` and `StringView`) as argument through a macro dispatch system.
- `string_join()` macro automatically inserts the null string.
- `string_split()` and `string_lines()` no longer appends a null string at the end of the array.
- Replace all `StringOwned` return type from `<collection>_to_string()` by the new `String` type.
- Use the new Array API in the operations that previously returned simple c arrays, i.e.: `<collection>_to_array()` and `string_split()`.
- Removed `string_null()` and `string_empty()` functions.
- Renamed `strings_memory_alloc()` and `strings_memory_dealloc()` to drop the extra `s`

### 📚 Documentation
- Update usage examples and the Feature section in README to reflect the new Array API and the String API changes.
- Added GitHub issues templates, code of conduct, contributing guidelines and security policy.

---

## 🎉 [v1.0.0-beta.3.2]() — 2026-04-26

It’s a small update this time as I’m short on time. Hope you enjoy it!

### ✨ Features
- Added `equals()`, `contains_all()` and `for_each()` operations to `util/collection.h`.
- Added `try-result` construct to `util/errors.h`.

### 🪲 Bug Fixes
- Use the string allocator in `to_string()` operation for all data structures; previously, the data structure allocator was used instead.

### 📚 Documentation
- Added missing information and fixed typos in CHANGELOG.
- Aligned FAQ with pair header/source installation in README.
- Update usage examples in README to include the new `try-result` construct from `util/errors.h`.

---

## 🎉 [v1.0.0-beta.3.1]() — 2026-04-19

A very tiny update that distributes the library as a header/source pair files.

### 📚 Documentation
- Document header/source pair installation in README.

---

## 🎉 [v1.0.0-beta.3]() — 2026-04-19

A small update that refines the String API and brings other small changes.

### ✨ Features
- Added `index_of()`, `last_index_of()` and `replace()` operations to `util/string.h`.
- Added `value_of()` operation to `util/string.h`.

### ✏️ Changes
- Removed redundant `clone()` operation from `util/string.h`.
- Renamed `compare_pointers()` to `pointer_compare()` in `util/functions.h`.
- Removed `key_equals` construct and renamed `compare_keys` to `key_compare` in `tree_map.h`.
- Remove `equals` construct in favor of `compare` in `tree_set.h` and `priority_queue.h`.
- Moved `string_hash()` operation from `util/functions.h` to `util/string.h`.
- Prefix `index_of()`, `last_index_of()`, and `replace()` implementations with underscores and remove documentation in `util/string.h`.

### 🪲 Bug Fixes
- Add missing `util/string.h` include in `libcdsa.h` header file.
- Ensure null-terminator is placed in result string from `concat()` operation of `util/string.h`.
- Prevent heap corruption in `format()` of `util/string.h`.
- Prevent buffer overflow and correct off-by-one errors in `concat()`, `replace_char()`, `split()`, `to_uppercase()` and `to_lower_case()` operations of `util/string.h`.

---

## 🎉 [v1.0.0-beta.2]() — 2026-04-12

This update introduces the new String API alongside with some bug fixes. Enjoy!

### ✨ Features
- Introduce the new `String` API (`util/string.h`) with owned and view semantics.
- Added `StringOwned` as heap-allocated, mutable string type.
- Added `StringView` as lightweight non-owning string view.
- Core operations: concat, substring, replace, strip, join, and more.

### ✏️ Changes
- Replace `BiConsumer` with `BiOperator` in `reduce()` operation of `array_list.h` and `linked_list.h` to match the intended API.
- Improve performance of `find_last()`, `last_index_where()` and `last_index_of()` in `array_list.h` and `linked_list.h`
  by replacing iteration direction from forward to backward.
- Replace all `to_string()` operations return type from `char*` to `StringOwned` of the new String API.

### 🪲 Bug Fixes
- Aligned internal key-value pair layout with `MapEntry` to avoid undefined behavior in `hash_map.h` and `tree_map.h`.
- Correct `higher()`, `ceiling()`, `floor()` and `lower()` behavior for missing keys in `tree_map.h`.
- Correct `higher()`, `ceiling()`, `floor()` and `lower()` behavior for nonexistent elements in `tree_set.h`.

### 📚 Documentation
- Update usage examples to match the new String API in README, check it [here](README.md#usage).

---

## 🎉 [v1.0.0-beta.1]() — 2026-04-05

Another incremental change to the beta, this release brings a few new features and more modularity to the library.

### ✨ Features
- Added `reduce()` operation to `ArrayList` and `LinkedList`.
- Added `iterator_at()` operation to `Deque`, `ArrayList`, `LinkedList`, `TreeMap` and `TreeSet` to allow creation of iterators at arbitrary positions.
- Added `reverse()` operation to `Deque`.
- Added `util/version.h` header file with version information macros.

### ✏️ Changes
- Removed all data structures includes from `for_each.h`. Now to work, it should be placed last,
  after all data structures includes in the client code unless the `libcdsa.h` header is being used instead.
- Removed both `hash_set.h` and `tree_map.h` includes from `sets.h`. Now to work, it should be placed last,
  after both `hash_set.h` or `tree_map.h` includes in the client code unless the `libcdsa.h` header is being used instead.
- Moved `sets.h` from `set/` to `util/` module since it is a utility and not a core data structure.
- Prefixed all include guards with `LIBCDSA_` to prevent possible name collisions with client code.
- Simplified `tree_map.h` by removing redundant shortcut functions while renaming others, check it [here](https://github.com/ayevexy/libcdsa/commit/1743eb32).
- Renamed `contains_entry()` to `contains()` in `hash_map.h` and `tree_map.h`.
- Renamed all `set_destructor` functions to `change_destructor`.
- Added `const` qualifier to `key` member of `MapEntry`.

### 🪲 Bug Fixes
- Prevent overflow in threshold calculation in `hash_map.h` and `hash_set.h`.

### 📚 Documentation
- Added [Frequently Asked Questions](README.md#frequently-asked-questions) section to README.
- Improved array list usage example and added one for hash map in README, check it [here](README.md#usage).

### ⚙️ Build
- Generate static library by default instead of a shared libray in `CMakeLists.txt`.

---

## 🎉 [v1.0.0-beta]() — 2026-03-29

This is a beta release. The API is not yet stable and may change before v1.0.0.

### ✨ Features
- Core data structures implemented
- Core algorithms implemented
- Iteration abstractions
- Built-in error handling system
- Other useful utilities

### 🪲 Bug Fixes
- No significant bugs found at moment
- Help finding them!

### 🧪 Testing
- Considerable test coverage
- Tests as usage examples

### 📚 Documentation
- README with installation, usage and build instructions
- Inline documentation per module

### ⚙️ Notes
- This is a **beta version**, intended for testing and feedback
- Bugs and edge cases may appear
- Performance optimizations are still pending
- API is subject to change before stable release