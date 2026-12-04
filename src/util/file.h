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
 * @brief File system error constants.
 */
extern const Error FILE_SYSTEM_ERROR;
extern const Error FILE_INPUT_OUTPUT_ERROR;
extern const Error FILE_NOT_FOUND_ERROR;
extern const Error FILE_ALREADY_EXISTS_ERROR;
extern const Error FILE_ACCESS_DENIED_ERROR;
extern const Error FILE_DIRECTORY_NOT_EMPTY_ERROR;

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
 * @brief Creates a file.
 *
 * @param path the file path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if a path component does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the path is denied
 * @exception FILE_ALREADY_EXISTS_ERROR if the file already exists
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_create(path) file_create(path_view(path))

void (file_create)(PathView path);

#ifdef __linux__

/**
 * @brief Creates a directory.
 *
 * @param path the directory path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if a path component does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the path is denied
 * @exception FILE_ALREADY_EXISTS_ERROR if the file already exists
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_create_directory(path) file_create_directory(path_view(path))

void (file_create_directory)(PathView path);

/**
 * @brief Lists the contents of a directory.
 *
 * @param path the directory path
 *
 * @return an array containing the names of each directory entry
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation fails
 */
#define file_list_directory(path) file_list_directory(path_view(path))

Array(Path) (file_list_directory)(PathView path);

#endif

/**
 * @brief Checks whether a file exists.
 *
 * @param path the file path
 *
 * @return true if the file exists, false otherwise
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_exists(path) file_exists(path_view(path))

bool (file_exists)(PathView path);

#ifdef __linux__

/**
 * @brief Represents a file metadata.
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

/**
 * @brief Retrieves the metadata of a file.
 *
 * @param path the file path
 *
 * @return the file metadata
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if the file does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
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
 * @exception FILE_ACCESS_DENIED_ERROR if access to either files is denied
 * @exception FILE_INPUT_OUTPUT_ERROR if an I/O error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_copy(source, destination) file_copy(path_view(source), path_view(destination))

void (file_copy)(PathView source, PathView destination);

/**
 * @brief Moves or renames a file.
 *
 * @param old_path the old file path
 * @param new_path the new file path
 *
 * @exception NULL_POINTER_ERROR if old_path or new_path is null
 * @exception FILE_NOT_FOUND_ERROR if the source file does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_move(old_path, new_path) file_move(path_view(old_path), path_view(new_path))

void (file_move)(PathView old_path, PathView new_path);

/**
 * @brief Deletes a file.
 *
 * @param path the file path
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_NOT_FOUND_ERROR if the file does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_DIRECTORY_NOT_EMPTY_ERROR if the directory is not empty
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_delete(path) file_delete(path_view(path))

void (file_delete)(PathView path);

/**
 * @brief Deletes a file if it exists.
 *
 * @param path the file path
 *
 * @return true if the file was successfully deleted, false if it does not exist
 *
 * @exception NULL_POINTER_ERROR if path is null
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_DIRECTORY_NOT_EMPTY_ERROR if the directory is not empty
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_delete_if_exists(path) file_delete_if_exists(path_view(path))

bool (file_delete_if_exists)(PathView path);

/**
 * @brief A bitmask enum representing the file opening modes.
 */
typedef enum {
    FILE_READ         = 1 << 0,
    FILE_WRITE        = 1 << 1,
    FILE_APPEND       = 1 << 2,
    FILE_TRUNCATE     = 1 << 3
} FileOpenOption;

/**
 * @brief Represents a file stream.
 */
typedef struct FileStream FileStream;

/**
 * @brief Opens a file.
 *
 * @param path the file path
 * @param modes the file opening modes
 *
 * @return the opened file, or nullptr if the operation fails
 *
 * @exception NULL_POINTER_ERROR if path or modes is null
 * @exception ILLEGAL_ARGUMENT_ERROR if the file open modes is unknown
 * @exception FILE_NOT_FOUND_ERROR if the file does not exist
 * @exception FILE_ACCESS_DENIED_ERROR if access to the file is denied
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the file object fails
 */
#define file_open(path, modes) file_open(path_view(path), modes)

FileStream* (file_open)(PathView path, FileOpenOption modes);

/**
 * @brief Creates and opens a temporary file.
 *
 * @return the created temporary file, or nullptr if the operation fails
 *
 * @exception FILE_ACCESS_DENIED_ERROR if access to the temporary file is denied
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the file object fails
 */
FileStream* file_open_temporary(void);

/**
 * @brief Closes a file.
 *
 * @param file the file to close
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
void file_close(FileStream* file);

/**
 * @brief Reads data from a file.
 *
 * @param file the file to read from
 * @param buffer the buffer to store the data
 * @param size the number of bytes to read
 *
 * @return the number of bytes read
 *
 * @exception NULL_POINTER_ERROR if file or buffer is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
bytes file_read(FileStream* file, void* buffer, bytes size);

/**
 * @brief Reads a character from a file.
 *
 * @param file the file to read from
 *
 * @return the character read, or EOF if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
int file_read_char(FileStream* file);

/**
 * @brief Reads a string line from a file.
 *
 * @param file the file to read from
 * @param ... optional buffer size
 *
 * @return the line as a string, or nullptr on EOF or failure
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 * @exception MEMORY_ALLOCATION_ERROR if memory allocation for the string fails
 */
#define file_read_line(file, ...) file_read_line_(file, __VA_OPT__(__VA_ARGS__,) 256, __VA_ARGS__)

#define file_read_line_(file, size, ...) file_read_line(file, (char[size]){}, size)

String (file_read_line)(FileStream* file, char* buffer, bytes size);

/**
 * @brief Writes data to a file.
 *
 * @param file the file to write to
 * @param buffer the data to write
 * @param size the number of bytes to write
 *
 * @return the number of bytes written
 *
 * @exception NULL_POINTER_ERROR if file or buffer is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
bytes file_write(FileStream* file, const void* buffer, bytes size);

/**
 * @brief Writes a character to a file.
 *
 * @param file the file to write to
 * @param character the character to write
 *
 * @return the character written, or EOF if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
int file_write_char(FileStream* file, int character);

/**
 * @brief Writes a formatted string to a file.
 *
 * @param file the file to write to
 * @param string the string format
 * @param ... optional arguments
 *
 * @return the number of characters written, or a negative value if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file or string.data is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_write_string(file, string, ...) file_write_string(file, string_view(string) __VA_OPT__(,) __VA_ARGS__)

int (file_write_string)(FileStream* file, StringView string, ...);

/**
 * @brief Writes a formatted string to a file.
 *
 * @param file the file to write to
 * @param string the string format
 * @param parameters optional arguments
 *
 * @return the number of characters written, or a negative value if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file or string.data is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
#define file_write_string_variadic(file, string, parameters) file_write_string_variadic(file, string_view(string), parameters)

int (file_write_string_variadic)(FileStream* file, StringView string, va_list parameters);

/**
 * @brief Enumeration of file seek origins.
 */
typedef enum {
    FILE_SEEK_BEGIN,
    FILE_SEEK_CURRENT,
    FILE_SEEK_END
} FileSeekOrigin;

/**
 * @brief Changes the file position.
 *
 * @param file the file whose position to change
 * @param offset the offset from the origin
 * @param origin the position from which the offset is calculated
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
void file_seek(FileStream* file, long offset, FileSeekOrigin origin);

/**
 * @brief Gets the current file position.
 *
 * @param file the file whose position to get
 *
 * @return the current file position, or -1 if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
long file_position(FileStream* file);

/**
 * @brief Resets the file position to the beginning.
 *
 * @param file the file to rewind
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
void file_rewind(FileStream* file);

/**
 * @brief Checks whether the end of the file has been reached.
 *
 * @param file the file to check
 *
 * @return true if the end of the file has been reached, false otherwise
 *
 * @exception NULL_POINTER_ERROR if file is null
 */
bool file_at_end(FileStream* file);

/**
 * @brief Flushes the file.
 *
 * @param file the file to flush
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
void file_flush(FileStream* file);

#ifdef __linux__

/**
 * @brief Changes the size of a file.
 *
 * @param file the file to truncate
 * @param size the new file size in bytes
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
void file_truncate(FileStream* file, bytes size);

#endif

/**
 * @brief Retrieves the size of a file.
 *
 * @param file the file
 *
 * @return the size in bytes, or -1 if the operation fails
 *
 * @exception NULL_POINTER_ERROR if file is null
 * @exception FILE_INPUT_OUTPUT_ERROR if an input/output error occurs
 * @exception FILE_SYSTEM_ERROR if a file system error occurs
 */
bytes file_size(FileStream* file);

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
