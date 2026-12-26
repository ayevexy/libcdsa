#define _GNU_SOURCE
#define _XOPEN_SOURCE 700
#include "core/file.h"

#include "core/errors.h"
#include "core/constraints.h"
#include "core/memory.h"
#include "core/array.h"
#include "core/string.h"

#include <stdio.h>
#include <errno.h>
#include <string.h>

#ifdef __linux__

#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <ftw.h>

#endif

const Error FILE_NOT_FOUND_ERROR       = ERROR("FILE_NOT_FOUND_ERROR", "the requested file or directory does not exist");
const Error FILE_ALREADY_EXISTS_ERROR  = ERROR("FILE_ALREADY_EXISTS_ERROR", "the specified file or directory already exists");
const Error DIRECTORY_NOT_EMPTY_ERROR  = ERROR("DIRECTORY_NOT_EMPTY_ERROR", "the specified directory is not empty");

void (file_create)(PathView path) {
    if (require_non_null(path.data)) return;

    if (file_exists(path)) {
        set_error(FILE_ALREADY_EXISTS_ERROR, "file already exists");
        return;
    }

#ifdef __linux__
    if (path.data[path.length - 1] == PATH_SEPARATOR) {
        if (mkdir(path.data, 0755) == -1) {
            switch (errno) {
                case EEXIST: set_error(FILE_ALREADY_EXISTS_ERROR, "directory path already exists as a file"); break;
                default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
            }
        }
        return;
    }
#endif

    FILE* file = fopen(path.data, "w");
    if (!file) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return;
    }
    fclose(file);
}

#ifdef __linux__

void (file_create_all)(PathView path) {
    if (require_non_null(path.data)) return;

    if (file_exists(path)) {
        set_error(FILE_ALREADY_EXISTS_ERROR, "file already exists");
        return;
    }

    char buffer[PATH_MAX];

    if (path.length >= sizeof(buffer)) {
        set_error(INPUT_OUTPUT_ERROR, "path is too long");
        return;
    }
    memory_copy(path.data, buffer, path.length + 1);

    for (char *component = buffer; *component; component++) {
        if (*component != PATH_SEPARATOR || *(component + 1) == '\0') continue;

        *component = '\0';

        if (mkdir(buffer, 0755) == -1) {
            if (errno != EEXIST) {
                set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
                return;
            }
            struct stat status;

            if (stat(buffer, &status) == -1 || !S_ISDIR(status.st_mode)) {
                set_error(FILE_ALREADY_EXISTS_ERROR, "path component is not a directory");
                return;
            }
        }
        *component = PATH_SEPARATOR;
    }
    file_create(path);
}

Array(Path) (file_list)(PathView path) {
    if (require_non_null(path.data)) return nullptr;

    DIR* directory = opendir(path.data);
    if (!directory) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return nullptr;
    }

    errno = 0;
    int count = 0;
    struct dirent* entry;
    while ((entry = readdir(directory))) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        count++;
    }

    if (errno != 0) {
        const int error = errno;
        closedir(directory);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));
        return nullptr;
    }
    rewinddir(directory);

    Array(Path) entries = array_new(count, Path);
    if (!entries) {
        closedir(directory);
        return nullptr;
    }

    errno = 0;
    int index = 0;
    while ((entry = readdir(directory))) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        entries[index++] = path_new(entry->d_name);
    }

    if (errno != 0) {
        const int error = errno;
        array_destroy(&entries);
        closedir(directory);
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(error));
        return nullptr;
    }
    closedir(directory);

    return entries;
}

#endif

bool (file_exists)(PathView path) {
    if (require_non_null(path.data)) return false;

    FILE* file = fopen(path.data, "r");

    if (!file) {
        if (errno == ENOENT) {
            return false;
        }
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return false;
    }
    fclose(file);
    return true;
}

#ifdef __linux__

FileInfo (file_info)(PathView path) {
    if (require_non_null(path.data)) return (FileInfo) {};

    struct statx info;

    if (statx(AT_FDCWD, path.data, 0,
        STATX_TYPE | STATX_SIZE | STATX_BTIME | STATX_MTIME | STATX_ATIME, &info) == -1)
    {
        switch (errno) {
            case ENOENT: set_error(FILE_NOT_FOUND_ERROR, "no such file or directory"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        return (FileInfo) {};
    }

    return (FileInfo) {
        .size = info.stx_size,
        .is_regular = S_ISREG(info.stx_mode),
        .is_directory = S_ISDIR(info.stx_mode),
        .is_symbolic_link = S_ISLNK(info.stx_mode),
        .creation_time = info.stx_btime.tv_sec,
        .modified_time = info.stx_mtime.tv_sec,
        .access_time = info.stx_atime.tv_sec
    };
}

#endif

void (file_copy)(PathView source, PathView destination) {
    if (require_non_null(source.data)) return;
    if (require_non_null(destination.data)) return;

    FILE* input = nullptr, * output = nullptr;
    errno = 0;

    input = fopen(source.data, "rb");
    if (!input) {
        goto cleanup;
    }

    output = fopen(destination.data, "wb");
    if (!output) {
        goto cleanup;
    }

    constexpr bytes CAPACITY = 8192;
    uchar buffer[CAPACITY];
    bytes read;

    while ((read = fread(buffer, 1, sizeof(buffer), input)) > 0) {
        if (fwrite(buffer, 1, read, output) != read) {
            goto cleanup;
        }
    }

    if (ferror(input)) {
        errno = EIO;
    }

    cleanup:
        const int error = errno;
        if (input) fclose(input);
        if (output) fclose(output);
        switch (error) {
            case 0: break;
            case ENOENT: set_error(FILE_NOT_FOUND_ERROR, "no such file or directory"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
}

void (file_move)(PathView old_path, PathView new_path) {
    if (require_non_null(old_path.data)) return;
    if (require_non_null(new_path.data)) return;

    if (rename(old_path.data, new_path.data) == -1) {
        switch (errno) {
            case ENOENT:     set_error(FILE_NOT_FOUND_ERROR, "no such file or directory");  break;
            case EEXIST:     set_error(FILE_ALREADY_EXISTS_ERROR, "file already exists");   break;
            case ENOTEMPTY:  set_error(DIRECTORY_NOT_EMPTY_ERROR, "directory not empty");   break;
            default:         set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));          break;
        }
    }
}

void (file_delete)(PathView path) {
    if (require_non_null(path.data)) return;

    if (remove(path.data) == -1) {
        switch (errno) {
            case ENOENT:     set_error(FILE_NOT_FOUND_ERROR, "no such file or directory");  break;
            case ENOTEMPTY:  set_error(DIRECTORY_NOT_EMPTY_ERROR, "directory not empty");   break;
            default:         set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));          break;
        }
    }
}

bool (file_delete_if_exists)(PathView path) {
    if (require_non_null(path.data)) return false;

    if (remove(path.data) == 0) {
        return true;
    }
    switch (errno) {
        case ENOENT:     return false;
        case ENOTEMPTY:  set_error(DIRECTORY_NOT_EMPTY_ERROR, "directory not empty"); return false;
        default:         set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); return false;
    }
}

#ifdef __linux__

static int delete_entry(const char* path, const struct stat*, int, struct FTW*) {
    return remove(path);
}

void (file_delete_all)(PathView path) {
    if (nftw(path.data, delete_entry, 64, FTW_DEPTH | FTW_PHYS) != 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

#endif

static constexpr bytes MAX_BUFFER_CAPACITY = 4'294'967'296; // 4GB

struct FileStream {
    FILE* handle;
    uintsize offset;
    bytes size;
    bytes capacity;
    byte* buffer;
};

// also used by core/system.c and util/ipc.c
FileStream* file_new(void* handle) {
    FileStream* file = memory_try_alloc(sizeof(FileStream));
    if (!file) {
        return nullptr;
    }
    file->handle = handle;
    file->offset = 0;
    file->size = 0;
    file->capacity = 0;
    file->buffer = nullptr;
    return file;
}

static bool file_ensure_capacity(FileStream* file, bytes capacity) {
    if (capacity > MAX_BUFFER_CAPACITY) {
        return false;
    }
    if (file->capacity >= capacity) {
        return true;
    }
    constexpr int GROWTH_FACTOR = 2;

    uintsize new_capacity = file->capacity;
    while (new_capacity < capacity) {
        if (new_capacity > MAX_BUFFER_CAPACITY / GROWTH_FACTOR) {
            new_capacity = MAX_BUFFER_CAPACITY;
        } else {
            new_capacity *= GROWTH_FACTOR;
        }
    }
    byte* new_buffer = memory_try_realloc(file->buffer, new_capacity);

    if (!new_buffer) {
        return false;
    }
    file->buffer = new_buffer;
    file->capacity = new_capacity;

    return true;
}

static const char* file_open_modes(int modes) {
    const bool read = modes & FILE_READ;
    const bool write = modes & FILE_WRITE;
    const bool append = modes & FILE_APPEND;
    const bool truncate = modes & FILE_TRUNCATE;

    if (read && !write && !append) {
        return "r";
    }
    if (!read && write && !append) {
        return "w";
    }
    if (!read && write && append) {
        return "a";
    }
    if (read && write && !append && !truncate) {
        return "r+";
    }
    if (read && write && !append && truncate) {
        return "w+";
    }
    if (read && write && append) {
        return "a+";
    }
    return nullptr;
}

FileStream* (file_open)(PathView path, FileOpenOption modes) {
    if (require_non_null(path.data)) return nullptr;

    const char* raw_modes = file_open_modes(modes);
    if (!raw_modes) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "unknown file open modes");
        return nullptr;
    }

    FILE* stream = fopen(path.data, raw_modes);
    if (!stream) {
        switch (errno) {
            case EEXIST: set_error(FILE_ALREADY_EXISTS_ERROR, "file already exists"); break;
            default: set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno)); break;
        }
        return nullptr;
    }

    FileStream* file = file_new(stream);
    if (!file) {
        fclose(stream);
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize file stream");
        return nullptr;
    }

    return file;
}

FileStream* file_temp(void) {
    FILE* stream = tmpfile();

    if (!stream) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return nullptr;
    }
    FileStream* file = file_new(stream);

    if (!file) {
        fclose(stream);
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize file stream");
        return nullptr;
    }

    return file;
}

FileStream* file_mem(void) {
    static constexpr bytes INITIAL_CAPACITY = 1024; // 1KB

    FileStream* file = file_new(nullptr);

    if (!file) {
        set_error(INPUT_OUTPUT_ERROR, "failed to initialize file stream");
        return nullptr;
    }

    file->buffer = memory_try_alloc(INITIAL_CAPACITY);

    if (!file->buffer) {
        memory_dealloc(file);
        set_error(MEMORY_ALLOCATION_ERROR, "failed to allocate memory for in-memory file");
        return nullptr;
    }

    file->capacity = INITIAL_CAPACITY;

    return file;
}

void file_close(FileStream* file) {
    if (require_non_null(file)) return;

    if (file->handle && fclose(file->handle) == EOF) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    memory_dealloc(file->buffer);
    memory_dealloc(file);
}

bytes file_read(FileStream* file, void* buffer, bytes size) {
    if (require_non_null(file)) return 0;
    if (require_non_null(buffer)) return 0;

    if (!file->handle) {
        if (file->offset >= file->size) {
            return 0;
        }
        bytes available = file->size - file->offset;

        available = size > available ? available : size;
        memory_copy(file->buffer + file->offset, buffer, available);

        file->offset += available;
        return available;
    }
    const bytes read = fread(buffer, 1, size, file->handle);

    if (read < size && ferror(file->handle)) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return read;
}

int file_read_char(FileStream* file) {
    if (require_non_null(file)) return -1;

    if (!file->handle) {
        if (file->offset >= file->size) {
            return END_OF_STREAM;
        }
        return file->buffer[file->offset++];
    }

    const int c = fgetc(file->handle);

    if (c == EOF && ferror(file->handle)) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return c;
}

String (file_read_line)(FileStream* file, char* buffer, bytes size) {
    if (require_non_null(file)) return nullptr;
    if (require_non_null(buffer)) return nullptr;

    if (!file->handle) {
        if (file->offset >= file->size) {
            return nullptr;
        }
        const bytes available = file->size - file->offset;
        const char* start = (char*) file->buffer + file->offset;
        const char* end = memory_find(start, '\n', available);

        const bytes length = end ? (bytes) (end - start) : available;
        const bytes count = length < size - 1 ? length : size - 1;

        memory_copy(start, buffer, count);
        buffer[count] = '\0';

        file->offset += count;
        if (count == length && end) {
            file->offset++;
        }
        return string_new(buffer);
    }

    const char* line = fgets(buffer, (int) size, file->handle);
    if (!line && ferror(file->handle)) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return nullptr;
    }
    return line ? string_new(line) : nullptr;
}

bytes file_write(FileStream* file, const void* buffer, bytes size) {
    if (require_non_null(file)) return 0;
    if (require_non_null(buffer)) return 0;

    if (!file->handle) {
        if (size > MAX_BUFFER_CAPACITY - file->offset) {
            set_error(INPUT_OUTPUT_ERROR, "file capacity exceeded");
            return 0;
        }
        if (!file_ensure_capacity(file, file->offset + size)) {
            set_error(MEMORY_ALLOCATION_ERROR, "failed to resize in-memory file");
            return 0;
        }
        if (file->offset > file->size) {
            memory_set(file->buffer + file->size, 0, file->offset - file->size);
        }

        memory_copy(buffer, file->buffer + file->offset, size);
        file->offset += size;
        file->size = file->size > file->offset ? file->size : file->offset;
        return size;
    }

    const bytes written = fwrite(buffer, 1, size, file->handle);

    if (written < size && ferror(file->handle)) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return written;
}

int file_write_char(FileStream* file, int character) {
    if (require_non_null(file)) return -1;

    if (!file->handle) {
        if (MAX_BUFFER_CAPACITY - file->offset < 1) {
            set_error(INPUT_OUTPUT_ERROR, "file capacity exceeded");
            return END_OF_STREAM;
        }
        if (!file_ensure_capacity(file, file->offset + 1)) {
            set_error(MEMORY_ALLOCATION_ERROR, "failed to resize in-memory file");
            return END_OF_STREAM;
        }
        if (file->offset > file->size) {
            memory_set(file->buffer + file->size, 0, file->offset - file->size);
        }

        file->buffer[file->offset++] = character;
        file->size = file->size > file->offset ? file->size : file->offset;
        return character;
    }

    const int c = fputc(character, file->handle);

    if (c < 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return c;
}

int (file_write_string)(FileStream* file, StringView string, ...) {
    va_list parameters = {};
    va_start(parameters, string);

    const int bytes = file_write_string_variadic(file, string, parameters);
    va_end(parameters);

    return bytes;
}

int (file_write_string_variadic)(FileStream* file, StringView string, va_list parameters) {
    if (require_non_null(file)) return 0;
    if (require_non_null(string.data)) return 0;

    if (!file->handle) {
        va_list copy_parameters;
        va_copy(copy_parameters, parameters);

        const int needed = vsnprintf(nullptr, 0, string.data, copy_parameters);
        va_end(copy_parameters);

        if (needed < 0) {
            set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
            return 0;
        }
        if (needed > MAX_BUFFER_CAPACITY - file->offset) {
            set_error(INPUT_OUTPUT_ERROR, "file capacity exceeded");
            return 0;
        }
        if (!file_ensure_capacity(file, file->offset + needed + 1)) {
            set_error(MEMORY_ALLOCATION_ERROR, "failed to resize in-memory file");
            return 0;
        }
        if (file->offset > file->size) {
            memory_set(file->buffer + file->size, 0, file->offset - file->size);
        }

        const byte previous = file->buffer[file->offset + needed];
        va_copy(copy_parameters, parameters);

        const int written = vsnprintf((char*) file->buffer + file->offset, file->capacity - file->offset, string.data, copy_parameters);
        va_end(copy_parameters);

        file->buffer[file->offset + needed] = previous;

        if (written < 0) {
            set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
            return written;
        }

        file->offset += written;
        file->size = file->size > file->offset ? file->size : file->offset;

        return written;
    }

    const int written = vfprintf(file->handle, string.data, parameters);

    if (written < 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }

    return written;
}

void file_seek(FileStream* file, long offset, FileSeekOrigin origin) {
    if (require_non_null(file)) return;

    if (!file->handle) {
        uintsize base = 0;

        switch (origin) {
            case FILE_SEEK_BEGIN:    base = 0;             break;
            case FILE_SEEK_CURRENT:  base = file->offset;  break;
            case FILE_SEEK_END:      base = file->size;    break;

            default: set_error(ILLEGAL_ARGUMENT_ERROR, "invalid file seek origin"); return;
        }

        if (offset < 0) {
            const uintsize magnitude = (uintsize) (-(offset + 1)) + 1;

            if (magnitude > base) {
                set_error(INPUT_OUTPUT_ERROR, "negative offset");
                return;
            }

            file->offset = base - magnitude;
        } else {
            if (offset > MAX_BUFFER_CAPACITY - base) {
                set_error(INPUT_OUTPUT_ERROR, "offset overflow");
                return;
            }
            file->offset = base + (uintsize) offset;
        }

        return;
    }

    if (fseek(file->handle, offset, origin) != 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

long file_position(FileStream* file) {
    if (require_non_null(file)) return -1;

    if (!file->handle) {
        return file->offset;
    }

    const long position = ftell(file->handle);

    if (position == -1L) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
    return position;
}

void file_rewind(FileStream* file) {
    if (require_non_null(file)) return;

    if (!file->handle) {
        file->offset = 0;
        return;
    }

    if (fseek(file->handle, 0L, SEEK_SET) != 0) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

bool file_at_end(FileStream* file) {
    if (require_non_null(file)) return false;

    if (!file->handle) {
        return file->offset >= file->size;
    }
    return feof(file->handle);
}

void file_flush(FileStream* file) {
    if (require_non_null(file)) return;

    if (!file->handle) return;

    if (fflush(file->handle) == EOF) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

#ifdef __linux__

void file_truncate(FileStream* file, bytes size) {
    if (require_non_null(file)) return;

    if (!file->handle) {
        if (size > MAX_BUFFER_CAPACITY) {
            set_error(INPUT_OUTPUT_ERROR, "file capacity exceeded");
            return;
        }
        if (size > file->capacity && !file_ensure_capacity(file, size)) {
            set_error(MEMORY_ALLOCATION_ERROR, "failed to resize in-memory file");
            return;
        }
        if (size > file->size) {
            memory_set(file->buffer + file->size, 0, size - file->size);
        }
        file->size = size;
        if (file->offset > size) {
            file->offset = size;
        }
        return;
    }

    if (ftruncate(fileno(file->handle), (off_t) size) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

#endif

bytes file_size(FileStream* file) {
    if (require_non_null(file)) return -1;

    if (!file->handle) {
        return file->size;
    }

    const long position = ftell(file->handle);
    if (position == -1L) {
        goto failure;
    }
    if (fseek(file->handle, 0, SEEK_END) != 0) {
        goto failure;
    }

    const long size = ftell(file->handle);
    if (size == -1L) {
        fseek(file->handle, position, SEEK_SET);
        goto failure;
    }
    if (fseek(file->handle, position, SEEK_SET) != 0) {
        goto failure;
    }
    return size;

    failure:
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return 0;
}

#ifdef __linux__

void file_lock(FileStream* file, FileLockMode mode) {
    if (require_non_null(file)) return;

    if (mode != FILE_LOCK_SHARED && mode != FILE_LOCK_EXCLUSIVE) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid file lock mode");
        return;
    }

    const int descriptor = file_descriptor(file);

    if (descriptor == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "file is backed by memory");
        return;
    }

    const int operation = mode == FILE_LOCK_SHARED ? LOCK_SH : LOCK_EX;

    if (flock(descriptor, operation) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

bool file_try_lock(FileStream* file, FileLockMode mode) {
    if (require_non_null(file)) return false;

    if (mode != FILE_LOCK_SHARED && mode != FILE_LOCK_EXCLUSIVE) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "invalid file lock mode");
        return false;
    }

    const int descriptor = file_descriptor(file);

    if (descriptor == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "file is backed by memory");
        return false;
    }

    const int operation = mode == FILE_LOCK_SHARED ? LOCK_SH : LOCK_EX;

    if (flock(descriptor, operation | LOCK_NB) == -1) {
        if (errno == EWOULDBLOCK) {
            return false;
        }
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
        return false;
    }
    return true;
}

void file_unlock(FileStream* file) {
    if (require_non_null(file)) return;

    const int descriptor = file_descriptor(file);

    if (descriptor == -1) {
        set_error(ILLEGAL_ARGUMENT_ERROR, "file is backed by memory");
        return;
    }
    if (flock(descriptor, LOCK_UN) == -1) {
        set_error(INPUT_OUTPUT_ERROR, "%s", strerror(errno));
    }
}

int file_descriptor(FileStream* file) {
    if (require_non_null(file)) return -1;

    return file->handle ? fileno(file->handle) : -1;
}

#endif

Path (path_file_name)(PathView path) {
    if (require_non_null(path.data)) return nullptr;
    if (path.length == 0) return nullptr;

    const char* file_name = strrchr(path.data, PATH_SEPARATOR);

    return path_new(file_name ? file_name + 1 : path.data);
}

String (path_extension)(PathView path) {
    if (require_non_null(path.data)) return nullptr;
    if (path.length == 0) return nullptr;

    const char* file_name = strrchr(path.data, PATH_SEPARATOR);
    const char* extension = strrchr(file_name ? file_name + 1 : path.data, '.');

    if (!extension) return nullptr;

    return string_new(extension + 1);
}

Path (path_parent)(PathView path) {
    if (require_non_null(path.data)) return nullptr;
    if (path.length == 0) return nullptr;

    int end = path.length;

    while (end > 0 && path.data[end - 1] != PATH_SEPARATOR) {
        end--;
    }
    if (end == 0) {
        return nullptr;
    }
    while (end > 1 && path.data[end - 1] == PATH_SEPARATOR) {
        end--;
    }

    return path_new(((PathView) {
        .data = path.data,
        .length = end
    }));
}

Path (path_root)(PathView path) {
    if (require_non_null(path.data)) return nullptr;
    if (path.length == 0) return nullptr;

    int end = 0;

    while (end < path.length && path.data[end] != PATH_SEPARATOR) {
        end++;
    }
    if (end == 0) end = 1;
    else if (end == path.length) return nullptr;

    return path_new(((PathView) {
        .data = path.data,
        .length = end
    }));
}

int (path_depth)(PathView path) {
    if (require_non_null(path.data)) return 0;

    int depth = 0;
    for (int i = 0; i < path.length; i++) {
        if (path.data[i] != PATH_SEPARATOR && (i == 0 || path.data[i - 1] == PATH_SEPARATOR)) {
            depth++;
        }
    }
    return depth;
}

bool (path_starts_with)(PathView path, PathView other) {
    if (require_non_null(path.data)) return false;
    if (require_non_null(other.data)) return false;

    if (other.length == 0) return true;
    if (path.length < other.length) return false;

    if (strncmp(path.data, other.data, other.length) != 0) return false;

    return path.length == other.length
        || other.data[other.length - 1] == PATH_SEPARATOR
        || path.data[other.length] == PATH_SEPARATOR;
}

bool (path_ends_with)(PathView path, PathView other) {
    if (require_non_null(path.data)) return false;
    if (require_non_null(other.data)) return false;

    if (other.length == 0) return true;
    if (path.length < other.length) return false;

    const int offset = path.length - other.length;

    if (strncmp(path.data + offset, other.data, other.length) != 0) return false;

    return offset == 0
        || other.data[0] == PATH_SEPARATOR
        || path.data[offset - 1] == PATH_SEPARATOR;
}

bool (path_is_absolute)(PathView path) {
    if (require_non_null(path.data)) return false;

    return path.data[0] == PATH_SEPARATOR;
}

bool (path_is_relative)(PathView path) {
    if (require_non_null(path.data)) return false;

    return path.data[0] != PATH_SEPARATOR;
}

bool (path_is_root)(PathView path) {
    if (require_non_null(path.data)) return false;

    return path.data[0] == PATH_SEPARATOR && path.length == 1;
}

bool (path_has_extension)(PathView path, StringView extension) {
    if (require_non_null(path.data)) return false;
    if (path.length == 0) return false;

    const char* file_name = strrchr(path.data, PATH_SEPARATOR);
    const char* file_extension = strrchr(file_name ? file_name + 1 : path.data, '.');

    if (!file_extension) return false;

    return strcmp(file_extension + 1, extension.data) == 0;
}

Path (path_resolve)(PathView path, PathView other) {
    if (require_non_null(path.data)) return nullptr;
    if (require_non_null(other.data)) return nullptr;

    if (other.length == 0) {
        return string_new(path);
    }
    if (other.data[0] == PATH_SEPARATOR) {
        return string_new(other);
    }
    if (path.length == 0) {
        return string_new(other);
    }
    if (path.data[path.length - 1] == PATH_SEPARATOR) {
        return string_concat(path, other);
    }
    StringBuilder* builder; Error error = attempt(builder = string_builder_new(path.length + other.length + 1));

    if (error != NO_ERROR) {
        set_error(error, error_description());
        return nullptr;
    }
    string_builder_append(builder, path);
    string_builder_append(builder, PATH_SEPARATOR);
    string_builder_append(builder, other);

    return string_builder_build(builder);
}

Path (path_normalize)(PathView path) {
    if (require_non_null(path.data)) return nullptr;
    if (path.length == 0) return nullptr;

    StringBuilder* builder; Error error = attempt(builder = string_builder_new(path.length));

    if (error != NO_ERROR) {
        set_error(error, error_description());
        return nullptr;
    }

    const bool absolute = path.data[0] == PATH_SEPARATOR;

    if (absolute) {
        string_builder_append(builder, PATH_SEPARATOR);
    }

    int i = 0;

    while (i < path.length) {
        while (i < path.length && path.data[i] == PATH_SEPARATOR) {
            i++;
        }

        const int start = i;

        while (i < path.length && path.data[i] != PATH_SEPARATOR) {
            i++;
        }

        const int length = i - start;

        if (length == 0) continue;

        if (length == 1 && path.data[start] == '.') {
            continue;
        }

        if (length == 2 && path.data[start] == '.' && path.data[start + 1] == '.') {
            if (string_builder_length(builder) > (absolute ? 1 : 0)) {
                while (string_builder_length(builder) > 0 &&
                    string_builder_data(builder)[string_builder_length(builder) - 1] != PATH_SEPARATOR
                ) {
                    string_builder_delete(builder, string_builder_length(builder) - 1, string_builder_length(builder));
                }

                if (string_builder_length(builder) > (absolute ? 1 : 0)) {
                    string_builder_delete(builder, string_builder_length(builder) - 1, string_builder_length(builder));
                }
            } else if (!absolute) {
                if (string_builder_length(builder) > 0) {
                    string_builder_append_char(builder, PATH_SEPARATOR);
                }
                string_builder_append(builder, "..");
            }

            continue;
        }

        if (string_builder_length(builder) > 0 &&
            string_builder_data(builder)[string_builder_length(builder) - 1] != PATH_SEPARATOR
        ) {
            string_builder_append_char(builder, PATH_SEPARATOR);
        }

        string_builder_append(builder, ((StringView) {
            .data = path.data + start,
            .length = length
        }));
    }

    return string_builder_build(builder);
}

Path (path_relativize)(PathView path, PathView other) {
    if (require_non_null(path.data)) return nullptr;
    if (require_non_null(other.data)) return nullptr;

    const bool absolute = path.data[0] == PATH_SEPARATOR;

    if (absolute != (other.data[0] == PATH_SEPARATOR)) return nullptr;

    int i = absolute ? 1 : 0;
    int j = absolute ? 1 : 0;

    while (i < path.length && j < other.length) {
        while (i < path.length && path.data[i] == PATH_SEPARATOR) i++;
        while (j < other.length && other.data[j] == PATH_SEPARATOR) j++;

        const int start_i = i;
        const int start_j = j;

        while (i < path.length && path.data[i] != PATH_SEPARATOR) i++;
        while (j < other.length && other.data[j] != PATH_SEPARATOR) j++;

        const int length_i = i - start_i;
        const int length_j = j - start_j;

        if (length_i != length_j || memcmp(path.data + start_i, other.data + start_j, length_i) != 0) {
            i = start_i;
            j = start_j;
            break;
        }
    }

    int count = 0;
    while (i < path.length) {
        while (i < path.length && path.data[i] == PATH_SEPARATOR) i++;
        if (i >= path.length) break;

        count++;
        while (i < path.length && path.data[i] != PATH_SEPARATOR) i++;
    }

    StringBuilder* builder; Error error = attempt(builder = string_builder_new(path.length + other.length));

    if (error != NO_ERROR) {
        set_error(error, error_description());
        return nullptr;
    }

    while (count-- > 0) {
        if (string_builder_length(builder) > 0) {
            string_builder_append_char(builder, PATH_SEPARATOR);
        }
        string_builder_append(builder, "..");
    }

    while (j < other.length) {
        while (j < other.length && other.data[j] == PATH_SEPARATOR) j++;
        if (j >= other.length) break;

        const int start = j;

        while (j < other.length && other.data[j] != PATH_SEPARATOR) j++;

        if (string_builder_length(builder) > 0) {
            string_builder_append_char(builder, PATH_SEPARATOR);
        }
        string_builder_append(builder, ((StringView) {
            .data = other.data + start,
            .length = j - start
        }));
    }
    return string_builder_build(builder);
}