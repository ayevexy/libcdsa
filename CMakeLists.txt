# ---- Project ----

cmake_minimum_required(VERSION 4.0)

project(libcdsa
        VERSION 1.0.0
        DESCRIPTION "General-Purpose Utility Library for C"
        SPDX_LICENSE "MIT"
        LANGUAGES C
)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ---- Plugins ----

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(FetchContent)

# ---- Library ----

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

add_library(${PROJECT_NAME}
        src/core/errors.c
        src/core/memory.c
        src/core/math.c
        src/core/array.c
        src/core/string.c
        src/core/optional.c
        src/core/file.c
        src/core/system.c

        src/collections/iterator.c
        src/collections/collection.c
        src/collections/sequence.c

        src/collections/list/array_list.c
        src/collections/list/linked_list.c
        src/collections/map/hash_map.c
        src/collections/map/tree_map.c
        src/collections/set/hash_set.c
        src/collections/set/tree_set.c
        src/collections/deque.c
        src/collections/priority_queue.c

        src/util/ipc.c
        src/util/sync.c
        src/util/allocators.c
        src/util/logging.c
        src/util/temporal.c
        src/util/base64.c
        src/util/uuid.c
)

add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

target_include_directories(${PROJECT_NAME} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}>
)

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
)

# ---- Development ----

option(ENABLE_SANITIZERS "Enable sanitizers" OFF)

add_library(compiler_warnings INTERFACE)
add_library(sanitizers INTERFACE)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(compiler_warnings INTERFACE
            -Wall
            -Wextra
            -Wpedantic
            -Werror
            -Werror=vla
            -Werror=variadic-macros
    )
endif()

if(ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sanitizers INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -g
    )
    target_link_options(sanitizers INTERFACE
            -fsanitize=address,undefined
    )
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
        $<BUILD_INTERFACE:compiler_warnings>
        $<BUILD_INTERFACE:sanitizers>
)

# ---- Installation ----

# Describe Package
write_basic_package_version_file(
        ${PROJECT_NAME}ConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMinorVersion
)

# Install Library
install(TARGETS ${PROJECT_NAME}
        EXPORT ${PROJECT_NAME}Targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install Headers
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
        FILES_MATCHING PATTERN "*.h"
)

# Export Targets
install(EXPORT ${PROJECT_NAME}Targets
        FILE ${PROJECT_NAME}Targets.cmake
        NAMESPACE ${PROJECT_NAME}::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Install Configuration Files
install(FILES
        ${PROJECT_NAME}Config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# ---- Test Dependencies ----

# Unity Test Framework
FetchContent_Declare(
        unity
        GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
        GIT_TAG v2.7.0
        EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(unity)

add_library(unity_test_framework OBJECT
        ${unity_SOURCE_DIR}/src/unity.c
)
target_include_directories(unity_test_framework PUBLIC
        ${unity_SOURCE_DIR}/src
)

# ---- Tests ----

enable_testing()

# ---- Unit ----

file(GLOB_RECURSE TEST_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/test/unit/*.c"
)

foreach(TEST_FILE ${TEST_FILES})

    file(RELATIVE_PATH TEST_PATH
            ${CMAKE_CURRENT_SOURCE_DIR}/test/unit
            ${TEST_FILE}
    )

    string(REPLACE "/" "." TEST_NAME "${TEST_PATH}")
    string(REGEX REPLACE "\\.c$" "" TEST_NAME "${TEST_NAME}")

    set(EXECUTABLE "unit.${TEST_NAME}")
    add_executable(${EXECUTABLE} ${TEST_FILE})

    target_include_directories(${EXECUTABLE} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/test/unit
    )

    target_link_libraries(${EXECUTABLE} PRIVATE
            ${PROJECT_NAME}
            compiler_warnings
            unity_test_framework
            sanitizers
    )

    add_test(NAME ${EXECUTABLE} COMMAND ${EXECUTABLE})

endforeach()

# ---- Benchmarks ----

option(BUILD_BENCHMARKS "Build benchmarks" OFF)

if(BUILD_BENCHMARKS)
    file(GLOB_RECURSE BENCH_FILES CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/test/perf/*.c"
    )

    foreach(BENCH_FILE ${BENCH_FILES})

        file(RELATIVE_PATH BENCH_PATH
                ${CMAKE_CURRENT_SOURCE_DIR}/test/perf
                ${BENCH_FILE}
        )

        string(REPLACE "/" "." BENCH_NAME "${BENCH_PATH}")
        string(REGEX REPLACE "\\.c$" "" BENCH_NAME "${BENCH_NAME}")

        set(EXECUTABLE "perf.${BENCH_NAME}")
        add_executable(${EXECUTABLE} ${BENCH_FILE})

        target_compile_definitions(${EXECUTABLE} PRIVATE
                _POSIX_C_SOURCE=200809L
        )

        target_include_directories(${EXECUTABLE} PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/test/perf
        )

        target_link_libraries(${EXECUTABLE} PRIVATE
                compiler_warnings
                ${PROJECT_NAME}
        )

        add_test(NAME ${EXECUTABLE} COMMAND ${EXECUTABLE})

    endforeach()
endif()