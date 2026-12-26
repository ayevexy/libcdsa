#ifndef LIBCDSA_FILE_H
#define LIBCDSA_FILE_H

/**
 * @file file.h
 * @brief Simple file handling abstraction.
 */

#include "core/types.h"
#include <stdarg.h>

typedef struct Error* Error;
typedef struct String* String;
typedef struct StringView StringView;

#define Array(T) T*

/**
 * @brief Error constants related to file operations.
 */
extern const Error FILE_NOT_FOUND_ERROR;
extern const Error FILE_ALREADY_EXISTS_ERROR;
extern const Error DIRECTORY_NOT_EMPTY_ERROR;

/**
 * @brief The path separator character.
 */
#define PATH_SEPARATOR '/'

/**
 * @brief Represents a filesystem path.
 */
typedef String Path;

/**
 * @brief Represents a non-owning view of a filesystem path.
 */
typedef StringView PathView;

/**
 * @brief Creates a file or directory.
 *
 * The path must end with PATH_SEPARATOR to create a directory;
 * otherwise, a file is created.
 *
 * @param path the file or directory path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_ALREADY_EXISTS_ERROR if the file or directory already exists
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 *
 * @note Directory creation is only supported on Linux.
 */
#define file_create(path) file_create(path_view(path))

void (file_create)(PathView path);

#ifdef __linux__

/**
 * @brief Creates a file or directory, including any missing parent directories.
 *
 * The path must end with PATH_SEPARATOR to create a directory;
 * otherwise, a file is created.
 *
 * @param path the file or directory path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_ALREADY_EXISTS_ERROR if the file or directory already exists
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_create_all(path) file_create_all(path_view(path))

void (file_create_all)(PathView path);

/**
 * @brief Lists the contents of a directory.
 *
 * @param path the directory path
 *
 * @return an array containing the names of the directory entries
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the path array fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_list(path) file_list(path_view(path))

Array(Path) (file_list)(PathView path);

#endif

/**
 * @brief Checks whether a file or directory exists.
 *
 * @param path the file or directory path
 *
 * @return true if the file or directory exists, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_exists(path) file_exists(path_view(path))

bool (file_exists)(PathView path);

/**
 * @brief Represents file metadata.
 */
typedef struct {
    bytes size;
    bool is_directory;
    bool is_regular;
    bool is_symbolic_link;
    int64 creation_time;
    int64 modified_time;
    int64 access_time;
} FileInfo;

#ifdef __linux__

/**
 * @brief Retrieves the metadata of a file or directory.
 *
 * @param path the file or directory path
 *
 * @return the file or directory metadata
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if the file does not exist
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_info(path) file_info(path_view(path))

FileInfo (file_info)(PathView path);

#endif

/**
 * @brief Copies a file to a destination path.
 *
 * @param source the path of the file to copy
 * @param destination the destination path
 *
 * @exception NULL_POINTER_ERROR if source or destination is null
 * @exception FILE_NOT_FOUND_ERROR if source does not exist
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_copy(source, destination) file_copy(path_view(source), path_view(destination))

void (file_copy)(PathView source, PathView destination);

/**
 * @brief Moves or renames a file or directory.
 *
 * @param old_path the old path
 * @param new_path the new path
 *
 * @exception NULL_POINTER_ERROR if old_path or new_path is null
 * @exception FILE_NOT_FOUND_ERROR if the source file or directory does not exist
 * @exception FILE_ALREADY_EXISTS_ERROR if the destination file or directory already exists
 * @exception DIRECTORY_NOT_EMPTY_ERROR if the destination is a directory and is not empty
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_move(old_path, new_path) file_move(path_view(old_path), path_view(new_path))

void (file_move)(PathView old_path, PathView new_path);

/**
 * @brief Deletes a file or an empty directory.
 *
 * @param path the file or directory path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if the file or directory does not exist
 * @exception DIRECTORY_NOT_EMPTY_ERROR if the directory is not empty
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_delete(path) file_delete(path_view(path))

void (file_delete)(PathView path);

/**
 * @brief Deletes a file or an empty directory if it exists.
 *
 * @param path the file or directory path
 *
 * @return true if the file or directory was successfully deleted, false if it does not exist
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception DIRECTORY_NOT_EMPTY_ERROR if the directory is not empty
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_delete_if_exists(path) file_delete_if_exists(path_view(path))

bool (file_delete_if_exists)(PathView path);

#ifdef __linux__

/**
 * @brief Deletes a file or directory and all its contents, recursively.
 *
 * @param path the file or directory path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_delete_all(path) file_delete_all(path_view(path))

void (file_delete_all)(PathView path);

#endif

/**
 * @brief A bitmask enum representing the file opening modes.
 *
 * Multiple options can be combined using bitwise OR.
 */
typedef enum {
    FILE_READ         = 1 << 0,
    FILE_WRITE        = 1 << 1,
    FILE_APPEND       = 1 << 2,
    FILE_TRUNCATE     = 1 << 3
} FileOpenOption;

/**
 * @brief Represents the end of a stream.
 */
constexpr int END_OF_STREAM = -1;

/**
 * @brief Represents a file stream.
 */
typedef struct FileStream FileStream;

/**
 * @brief Opens a file stream for a file.
 *
 * @param path the file path
 * @param modes the file opening options
 *
 * @return the opened file stream
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the file opening options are invalid
 * @exception FILE_NOT_FOUND_ERROR if the file does not exist
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_open(path, modes) file_open(path_view(path), modes)

FileStream* (file_open)(PathView path, FileOpenOption modes);

/**
 * @brief Opens a file stream for a temporary file.
 *
 * @return the file stream
 *
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
FileStream* file_temp(void);

/**
 * @brief Creates a file stream backed by an in-memory buffer.
 *
 * @return the file stream
 *
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
FileStream* file_mem(void);

/**
 * @brief Closes a file stream.
 *
 * @param file the file stream to close
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_close(FileStream* file);

/**
 * @brief Reads data from a file stream.
 *
 * @param file the file stream to read from
 * @param buffer the buffer to store the data
 * @param size the number of bytes to read
 *
 * @return the number of bytes read
 *
 * @exception NULL_POINTER_ERROR if file stream or buffer is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes file_read(FileStream* file, void* buffer, bytes size);

/**
 * @brief Reads a character from a file stream.
 *
 * @param file the file stream to read from
 *
 * @return the character read, or END_OF_STREAM if the end of the stream is reached
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
int file_read_char(FileStream* file);

/**
 * @brief Reads a line from a file stream.
 *
 * @param file the file stream to read from
 * @param size optional buffer size (defaults to 256)
 *
 * @return the line as a string, or nullptr if the end of the stream is reached
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_read_line(file, ...) file_read_line_(file, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define file_read_line_(file, size, ...) file_read_line(file, (char[size]){}, size)

String (file_read_line)(FileStream* file, char* buffer, bytes size);

/**
 * @brief Writes data to a file stream.
 *
 * @param file the file stream to write to
 * @param buffer the data to write
 * @param size the number of bytes to write
 *
 * @return the number of bytes written
 *
 * @exception NULL_POINTER_ERROR if file stream or buffer is null
 * @exception MEMORY_ALLOCATION_ERROR if resizing an in-memory file stream fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes file_write(FileStream* file, const void* buffer, bytes size);

/**
 * @brief Writes a character to a file stream.
 *
 * @param file the file stream to write to
 * @param character the character to write
 *
 * @return the character written
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception MEMORY_ALLOCATION_ERROR if resizing an in-memory file stream fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
int file_write_char(FileStream* file, int character);

/**
 * @brief Writes a formatted string to a file stream.
 *
 * @param file the file stream to write to
 * @param string the format string
 * @param ... optional arguments
 *
 * @return the number of characters written
 *
 * @exception NULL_POINTER_ERROR if file stream or string is null
 * @exception MEMORY_ALLOCATION_ERROR if resizing an in-memory file stream fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_write_string(file, string, ...) file_write_string(file, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (file_write_string)(FileStream* file, StringView string, ...);

/**
 * @brief Writes a formatted string to a file stream.
 *
 * @param file the file stream to write to
 * @param string the string format
 * @param parameters the format arguments
 *
 * @return the number of characters written
 *
 * @exception NULL_POINTER_ERROR if file stream or string is null
 * @exception MEMORY_ALLOCATION_ERROR if resizing an in-memory file stream fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
#define file_write_string_variadic(file, string, parameters) file_write_string_variadic(file, string_view(string), parameters)

int (file_write_string_variadic)(FileStream* file, StringView string, va_list parameters);

/**
 * @brief Enumeration of file stream seek origins.
 */
typedef enum {
    FILE_SEEK_BEGIN,
    FILE_SEEK_CURRENT,
    FILE_SEEK_END
} FileSeekOrigin;

/**
 * @brief Changes the file stream position.
 *
 * @param file the file stream whose position to change
 * @param offset the offset from the origin
 * @param origin the position from which the offset is calculated
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception ILLEGAL_ARGUMENT_ERROR if origin is invalid
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_seek(FileStream* file, long offset, FileSeekOrigin origin);

/**
 * @brief Gets the current file stream position.
 *
 * @param file the file stream whose position to get
 *
 * @return the current file stream position
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
long file_position(FileStream* file);

/**
 * @brief Resets the file stream position to the beginning.
 *
 * @param file the file stream to rewind
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_rewind(FileStream* file);

/**
 * @brief Checks whether the end of the file stream has been reached.
 *
 * @param file the file stream to check
 *
 * @return true if the end of the stream has been reached, false otherwise
 *
 * @exception NULL_POINTER_ERROR if file is null
 */
bool file_at_end(FileStream* file);

/**
 * @brief Flushes the file stream.
 *
 * @param file the file stream to flush
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_flush(FileStream* file);

#ifdef __linux__

/**
 * @brief Changes the size of a file stream.
 *
 * @param file the file stream to truncate
 * @param size the new size in bytes
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception MEMORY_ALLOCATION_ERROR if resizing an in-memory file stream fails
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_truncate(FileStream* file, bytes size);

#endif

/**
 * @brief Retrieves the size of a file stream.
 *
 * @param file the file stream
 *
 * @return the size in bytes
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bytes file_size(FileStream* file);

#ifdef __linux__

/**
 * @brief Specifies the mode of a file lock.
 */
typedef enum {
    FILE_LOCK_SHARED,
    FILE_LOCK_EXCLUSIVE
} FileLockMode;

/**
 * @brief Acquires a lock on the underlying file of a file stream.
 *
 * Blocks until the requested lock can be acquired.
 *
 * @param file the file stream
 * @param mode the lock mode
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid or file is backed by memory
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_lock(FileStream* file, FileLockMode mode);

/**
 * @brief Attempts to acquire a lock on the underlying file of a file stream without blocking.
 *
 * @param file the file stream
 * @param mode the lock mode
 *
 * @return true if the lock was acquired, false if it could not be acquired immediately
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception ILLEGAL_ARGUMENT_ERROR if mode is invalid or file is backed by memory
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
bool file_try_lock(FileStream* file, FileLockMode mode);

/**
 * @brief Releases a lock on the underlying file of a file stream.
 *
 * @param file the file stream
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception ILLEGAL_ARGUMENT_ERROR if file is backed by memory
 * @exception INPUT_OUTPUT_ERROR if an input/output error occurs
 */
void file_unlock(FileStream* file);

/**
 * @brief Retrieves the underlying file descriptor of a file stream.
 *
 * @param file the file stream
 *
 * @return the file descriptor, or -1 if unavailable
 *
 * @exception NULL_POINTER_ERROR if file is null
 */
int file_descriptor(FileStream* file);

#endif

/**
 * @brief Creates a path by copying the specified string.
 */
#define path_new string_new

/**
 * @brief Creates a path by referencing the specified string.
 */
#define path_ref string_ref

/**
 * @brief Creates a non-owning view of a path.
 */
#define path_view string_view

/**
 * @brief Destroys the specified path.
 */
#define path_destroy string_destroy

/**
 * @brief Destroys all paths.
 */
#define path_destroy_all string_destroy_all

/**
 * @brief Extracts the file name from a path.
 *
 * @param path the path
 *
 * @return a path containing the file name
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_file_name(path) path_file_name(path_view(path))

Path (path_file_name)(PathView path);

/**
 * @brief Extracts the file extension from a path.
 *
 * @param path the path
 *
 * @return a string containing the file extension
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_extension(path) path_extension(path_view(path))

String (path_extension)(PathView path);

/**
 * @brief Extracts the parent directory from a path.
 *
 * @param path the path
 *
 * @return a path containing the parent path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_parent(path) path_parent(path_view(path))

Path (path_parent)(PathView path);

/**
 * @brief Extracts the root directory from a path.
 *
 * @param path the path
 *
 * @return a path containing the root path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_root(path) path_root(path_view(path))

Path (path_root)(PathView path);

/**
 * @brief Returns the number of directory levels in a path.
 *
 * @param path the path
 *
 * @return the directory level depth
 *
 * @exception NULL_POINTER_ERROR if path is null
 */
#define path_depth(path) path_depth(path_view(path))

int (path_depth)(PathView path);

/**
 * @brief Checks whether a path starts with the specified path.
 *
 * @param path the path to check
 * @param other the path to compare against
 *
 * @return true if the path starts with the specified path at a component boundary, false otherwise
 *
 * @exception NULL_POINTER_ERROR if either path is null
 */
#define path_starts_with(path, other) path_starts_with(path_view(path), path_view(other))

bool (path_starts_with)(PathView path, PathView other);

/**
 * @brief Checks whether a path ends with the specified path.
 *
 * @param path the path to check
 * @param other the path to compare against
 *
 * @return true if the path ends with the specified path at a component boundary, false otherwise
 *
 * @exception NULL_POINTER_ERROR if either path is null
 */
#define path_ends_with(path, other) path_ends_with(path_view(path), path_view(other))

bool (path_ends_with)(PathView path, PathView other);

/**
 * @brief Checks whether the specified path is absolute.
 *
 * @param path the path
 *
 * @return true if the path is absolute, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 */
#define path_is_absolute(path) path_is_absolute(path_view(path))

bool (path_is_absolute)(PathView path);

/**
 * @brief Checks whether the specified path is relative.
 *
 * @param path the path
 *
 * @return true if the path is relative, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 */
#define path_is_relative(path) path_is_relative(path_view(path))

bool (path_is_relative)(PathView path);

/**
 * @brief Checks whether the specified path represents a root directory.
 *
 * @param path the path
 *
 * @return true if the path represents a root directory, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 */
#define path_is_root(path) path_is_root(path_view(path))

bool (path_is_root)(PathView path);

/**
 * @brief Checks whether the specified path has the given file extension.
 *
 * @param path the path
 * @param extension the file extension
 *
 * @return true if the path has the file extension, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 */
#define path_has_extension(path, extension) path_has_extension(path_view(path), string_view(extension))

bool (path_has_extension)(PathView path, StringView extension);

/**
 * @brief Resolves the specified path against another path.
 *
 * @param path the base path
 * @param other the path to resolve
 *
 * @return a new path containing the resolved path
 *
 * @exception NULL_POINTER_ERROR if either path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_resolve(path, other) path_resolve(path_view(path), path_view(other))

Path (path_resolve)(PathView path, PathView other);

/**
 * @brief Normalizes the specified path, removing redundant separators and resolving `.` and `..` components.
 *
 * @param path the path
 *
 * @return a new normalized path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_normalize(path) path_normalize(path_view(path))

Path (path_normalize)(PathView path);

/**
 * @brief Computes the relative path from the specified path to another path.
 *
 * @param path the source path
 * @param other the target path
 *
 * @return a new relative path, or null if the paths have incompatible roots
 *
 * @exception NULL_POINTER_ERROR if either path is null
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define path_relativize(path, other) path_relativize(path_view(path), path_view(other))

Path (path_relativize)(PathView path, PathView other);

/**
 * @brief Compares two paths lexicographically.
 */
#define path_compare string_compare

/**
 * @brief Checks whether two paths are lexicographically equals.
 */
#define path_equals string_equals

#endif
