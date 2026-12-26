#include "core/file.h"

#include "core/array.h"
#include "core/string.h"

#include "unity.h"

void setUp(void) {
    file_delete_if_exists("test_file.txt");
    file_delete_if_exists("test_dir/file_1.txt");
    file_delete_if_exists("test_dir/file_2.txt");
    file_delete_if_exists("test_dir");
    file_delete_if_exists("root/test_dir/test_file.txt");
    file_delete_if_exists("root/test_dir");
    file_delete_if_exists("root");
    file_delete_if_exists("foo/bar/baz/");
    file_delete_if_exists("foo/bar");
    file_delete_if_exists("foo");
    file_delete_if_exists("source.txt");
    file_delete_if_exists("destination.txt");
}

void tearDown(void) {

}

static void test_file_create(void) {
    // when
    file_create("test_file.txt");
    file_create("test_dir/");
    // then
    TEST_ASSERT_TRUE(file_exists("test_file.txt"));
    TEST_ASSERT_TRUE(file_exists("test_dir"));
    // clean up
    file_delete("test_file.txt");
    file_delete("test_dir");
}

#ifdef __linux__

static void test_file_create_all(void) {
    // when
    file_create_all("root/test_dir/test_file.txt");
    file_create_all("foo/bar/baz/");
    // then
    TEST_ASSERT_TRUE(file_exists("root/test_dir/test_file.txt"));
    TEST_ASSERT_TRUE(file_exists("foo/bar/baz/"));
    // clean up
    file_delete("root/test_dir/test_file.txt");
    file_delete("root/test_dir");
    file_delete("root");
    file_delete("foo/bar/baz");
    file_delete("foo/bar");
    file_delete("foo");
}

static void test_file_list(void) {
    // given
    file_create("test_dir/");
    file_create("test_dir/file_1.txt");
    file_create("test_dir/file_2.txt");
    // when
    Array(String) files = file_list("test_dir");
    // then
    TEST_ASSERT_EQUAL(2, array_length(files));
    TEST_ASSERT_EQUAL_STRING("file_2.txt", string_data(files[0]));
    TEST_ASSERT_EQUAL_STRING("file_1.txt", string_data(files[1]));
    // clean up
    array_obliterate(&files, string_destroy);
    file_delete("test_dir/file_1.txt");
    file_delete("test_dir/file_2.txt");
    file_delete("test_dir");
}

#endif

static void test_file_exists(void) {
    // given
    file_create("test_file.txt");
    // then
    TEST_ASSERT_TRUE(file_exists("test_file.txt"));
    TEST_ASSERT_FALSE(file_exists("nonexistent.txt"));
    // clean up
    file_delete("test_file.txt");
}

#ifdef __linux__

static void test_file_info(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    file_close(file);
    // when
    FileInfo file_metadata = file_info("test_file.txt");
    // then
    TEST_ASSERT_EQUAL(13, file_metadata.size);
    TEST_ASSERT_TRUE(file_metadata.is_regular);
    TEST_ASSERT_FALSE(file_metadata.is_directory);
    TEST_ASSERT_FALSE(file_metadata.is_symbolic_link);
}

#endif

static void test_file_copy(void) {
    // given
    FileStream* source = file_open("source.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(source, "Hello World!\n");
    file_close(source);
    // when
    file_copy("source.txt", "destination.txt");
    // then
    FileStream* destination = file_open("destination.txt", FILE_READ);
    String string = file_read_line(destination);
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(string));
    // clean up
    string_destroy(&string);
    file_close(destination);
    file_delete("source.txt");
    file_delete("destination.txt");
}

static void test_file_move(void) {
    // given
    file_create("test_file.txt");
    // when
    file_move("test_file.txt", "new_test_file.txt");
    // then
    TEST_ASSERT_FALSE(file_exists("test_file.txt"));
    TEST_ASSERT_TRUE(file_exists("new_test_file.txt"));
    // clean up
    file_delete("new_test_file.txt");
}

static void test_file_delete(void) {
    // given
    file_create("test_file.txt");
    // when
    file_delete("test_file.txt");
    // then
    TEST_ASSERT_FALSE(file_exists("test_file.txt"));
}

static void test_file_delete_if_exists(void) {
    // given
    file_create("test_file.txt");
    // then
    TEST_ASSERT_TRUE(file_delete_if_exists("test_file.txt"));
    TEST_ASSERT_FALSE(file_delete_if_exists("nonexistent.txt"));
}

#ifdef __linux__

static void test_file_delete_all(void) {
    // given
    file_create_all("root/test_dir/test_file.txt");
    // when
    file_delete_all("root");
    // then
    TEST_ASSERT_FALSE(file_exists("root/test_dir/test_file.txt"));
    TEST_ASSERT_FALSE(file_exists("root/test_dir"));
}

#endif

static void test_file_open_temporary(void) {
    // when
    FileStream* file = file_temp();
    // then
    TEST_ASSERT_NOT_NULL(file);
    // clean up
    file_close(file);
}

static void test_file_open_in_memory(void) {
    // when
    FileStream* file = file_mem();
    // then
    TEST_ASSERT_NOT_NULL(file);
    // clean up
    file_close(file);
}

static void test_file_read_and_write_data(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    uint8 input[] = { 1, 2, 3, 4, 5 };
    uint8 output[] = { 0, 0, 0, 0, 0 };
    // when
    file_write(file, input, 5);
    file_rewind(file);
    file_read(file, output, 5);
    // then
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, output, 5);
    // clean up
    file_close(file);
    file_delete("test_file.txt");
}

static void test_mem_file_read_and_write_data(void) {
    // given
    FileStream* file = file_mem();
    uint8 input[] = { 1, 2, 3, 4, 5 };
    uint8 output[] = { 0, 0, 0, 0, 0 };
    // when
    file_write(file, input, 5);
    file_rewind(file);
    file_read(file, output, 5);
    // then
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, output, 5);
    // clean up
    file_close(file);
}

static void test_file_read_and_write_char(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    char self = file_write_char(file, 'a');
    file_rewind(file);
    // when
    char c = file_read_char(file);
    // then
    TEST_ASSERT_EQUAL('a', c);
    TEST_ASSERT_EQUAL('a', self);
    // clean up
    file_close(file);
    file_delete("test_file.txt");
}

static void test_mem_file_read_and_write_char(void) {
    // given
    FileStream* file = file_mem();
    char self = file_write_char(file, 'a');
    file_rewind(file);
    // when
    char c = file_read_char(file);
    // then
    TEST_ASSERT_EQUAL('a', c);
    TEST_ASSERT_EQUAL('a', self);
    // clean up
    file_close(file);
}

static void test_file_read_line_and_write_string(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    int chars = file_write_string(file, "Hello World!\n");
    file_rewind(file);
    // when
    String string = file_read_line(file);
    String end_of_file = file_read_line(file);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(string));
    TEST_ASSERT_EQUAL(chars, 13);
    TEST_ASSERT_NULL(end_of_file);
    // clean up
    string_destroy(&string);
    file_close(file);
    file_delete("test_file.txt");
}

static void test_mem_file_read_line_and_write_string(void) {
    // given
    FileStream* file = file_mem();
    int chars = file_write_string(file, "Hello World!\n");
    file_rewind(file);
    // when
    String string = file_read_line(file);
    String end_of_file = file_read_line(file);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", string_data(string));
    TEST_ASSERT_EQUAL(chars, 13);
    TEST_ASSERT_NULL(end_of_file);
    // clean up
    string_destroy(&string);
    file_close(file);
}

#ifdef __linux__

static void test_file_truncate(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    file_rewind(file);
    // when
    file_truncate(file, 0);
    // then
    TEST_ASSERT_EQUAL(0, file_size(file));
    // clean up
    file_close(file);
    file_delete("test_file.txt");
}

static void test_mem_file_truncate(void) {
    // given
    FileStream* file = file_mem();
    file_write_string(file, "Hello World!\n");
    file_rewind(file);
    // when
    file_truncate(file, 0);
    // then
    TEST_ASSERT_EQUAL(0, file_size(file));
    // clean up
    file_close(file);
}

#endif

static void test_file_size(void) {
    // given
    FileStream* file = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    // when
    bytes size = file_size(file);
    // then
    TEST_ASSERT_EQUAL(13, size);
    // clean up
    file_close(file);
    file_delete("test_file.txt");
}

static void test_mem_file_size(void) {
    // given
    FileStream* file = file_mem();
    file_write_string(file, "Hello World!\n");
    // when
    bytes size = file_size(file);
    // then
    TEST_ASSERT_EQUAL(13, size);
    // clean up
    file_close(file);
}

#ifdef __linux__

static void test_file_lock(void) {
    // given
    FileStream* file = file_temp();
    // when
    file_lock(file, FILE_LOCK_EXCLUSIVE);
    // then
    file_unlock(file);
    // clean up
    file_close(file);
}

static void test_file_try_lock(void) {
    // given
    FileStream* file = file_temp();
    // when
    bool locked = file_try_lock(file, FILE_LOCK_EXCLUSIVE);
    // then
    TEST_ASSERT_TRUE(locked);
    // when
    file_unlock(file);
    // clean up
    file_close(file);
}

static void test_file_lock_contention(void) {
    // given
    FileStream* first = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    FileStream* second = file_open("test_file.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    // when
    file_lock(first, FILE_LOCK_EXCLUSIVE);
    // then
    TEST_ASSERT_FALSE(file_try_lock(second, FILE_LOCK_EXCLUSIVE));
    // when
    file_unlock(first);
    // then
    TEST_ASSERT_TRUE(file_try_lock(second, FILE_LOCK_EXCLUSIVE));
    // clean up
    file_unlock(second);
    file_close(first);
    file_close(second);
}

#endif

static void test_path_file_name(void) {
    // when
    Path name_a = path_file_name("/root/test/test_file.txt");
    Path name_b = path_file_name("/test/test_file.txt");
    Path name_c = path_file_name("/test_file.txt");
    Path name_d = path_file_name("");
    // then
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_a));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_b));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_c));
    TEST_ASSERT_NULL(string_data(name_d));
    // clean up
    path_destroy_all(&name_a, &name_b, &name_c);
}

static void test_path_extension(void) {
    // when
    String extension_a = path_extension("/root/test/test_file.txt");
    String extension_b = path_extension("/test/test_file.txt");
    String extension_c = path_extension("/test_file.txt");
    String extension_d = path_extension("");
    // then
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_a));
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_b));
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_c));
    TEST_ASSERT_NULL(string_data(extension_d));
    // clean up
    string_destroy_all(&extension_a, &extension_b, &extension_c);
}

static void test_path_parent(void) {
    // when
    Path parent_a = path_parent("/root/test/test_file.txt");
    Path parent_b = path_parent("/test/test_file.txt");
    Path parent_c = path_parent("/test_file.txt");
    Path parent_d = path_parent("");
    // then
    TEST_ASSERT_EQUAL_STRING("/root/test", string_data(parent_a));
    TEST_ASSERT_EQUAL_STRING("/test", string_data(parent_b));
    TEST_ASSERT_EQUAL_STRING("/", string_data(parent_c));
    TEST_ASSERT_NULL(parent_d);
    // clean up
    path_destroy_all(&parent_a, &parent_b, &parent_c);
}

static void test_path_root(void) {
    // when
    Path root_a = path_root("/root/test/test_file.txt");
    Path root_b = path_root("/test/test_file.txt");
    Path root_c = path_root("/test_file.txt");
    Path root_d = path_root("");
    Path root_e = path_root("root/test/test_file.txt");
    // then
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_a));
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_b));
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_c));
    TEST_ASSERT_NULL(root_d);
    TEST_ASSERT_EQUAL_STRING("root", string_data(root_e));
    // clean up
    path_destroy_all(&root_a, &root_b, &root_c, &root_e);
}

static void test_path_depth(void) {
    // then
    TEST_ASSERT_EQUAL(3, path_depth("/root/test/test_file.txt"));
    TEST_ASSERT_EQUAL(2, path_depth("/test/test_file.txt"));
    TEST_ASSERT_EQUAL(1, path_depth("/test_file.txt"));
    TEST_ASSERT_EQUAL(0, path_depth(""));
    TEST_ASSERT_EQUAL(3, path_depth("root/test/test_file.txt"));
}

static void test_path_starts_with(void) {
    // then
    TEST_ASSERT_TRUE(path_starts_with("/root/test/test_file.txt", "/root"));
    TEST_ASSERT_FALSE(path_starts_with("/root/test/test_file.txt", "/roo"));
    TEST_ASSERT_FALSE(path_starts_with("/root/test/test_file.txt", "/rooted"));
    TEST_ASSERT_TRUE(path_starts_with("/root/test/test_file.txt", "/root/test/test_file.txt"));
    TEST_ASSERT_TRUE(path_starts_with("/root/test/test_file.txt", "/root/"));
    TEST_ASSERT_TRUE(path_starts_with("/root/test/test_file.txt", "/"));
    TEST_ASSERT_FALSE(path_starts_with("root/test", "/root"));
    TEST_ASSERT_FALSE(path_starts_with("rooted/test", "root"));
    TEST_ASSERT_TRUE(path_starts_with("/root/test", ""));
}

static void test_path_ends_with(void) {
    // then
    TEST_ASSERT_TRUE(path_ends_with("/root/test/test_file.txt", "test_file.txt"));
    TEST_ASSERT_TRUE(path_ends_with("/root/test/test_file.txt", "test/test_file.txt"));
    TEST_ASSERT_FALSE(path_ends_with("/root/test/test_file.txt", "oot/test/test_file.txt"));
    TEST_ASSERT_TRUE(path_ends_with("/root/test/test_file.txt", "/root/test/test_file.txt"));
    TEST_ASSERT_TRUE(path_ends_with("/root/test/test_file.txt", "/test_file.txt"));
    TEST_ASSERT_TRUE(path_ends_with("/root/test/test_file.txt", ""));
    TEST_ASSERT_TRUE(path_ends_with("/root/test", "test"));
    TEST_ASSERT_FALSE(path_ends_with("/root/testing", "test"));
    TEST_ASSERT_TRUE(path_ends_with("root/test", "root/test"));
}

static void test_path_is_absolute(void) {
    // given
    Path absolute = path_ref("/test/test_file.txt");
    Path relative = path_ref("test/test_file.txt");
    // then
    TEST_ASSERT_TRUE(path_is_absolute(absolute));
    TEST_ASSERT_FALSE(path_is_absolute(relative));
    // clean up
    path_destroy_all(&absolute, &relative);
}

static void test_path_is_relative(void) {
    // given
    Path absolute = path_ref("/test/test_file.txt");
    Path relative = path_ref("test/test_file.txt");
    // then
    TEST_ASSERT_FALSE(path_is_relative(absolute));
    TEST_ASSERT_TRUE(path_is_relative(relative));
    // clean up
    path_destroy_all(&absolute, &relative);
}

static void test_path_is_root(void) {
    // given
    Path root = path_ref("/");
    Path non_root = path_ref("/test");
    // then
    TEST_ASSERT_TRUE(path_is_root(root));
    TEST_ASSERT_FALSE(path_is_root(non_root));
    // clean up
    path_destroy_all(&root, &non_root);
}

static void test_path_has_extension(void) {
    // given
    Path text = path_ref("test_file.txt");
    Path zip = path_ref("zip_file.zip");
    Path dir = path_ref("test");
    Path empty = path_ref("");
    // then
    TEST_ASSERT_TRUE(path_has_extension(text, "txt"));
    TEST_ASSERT_TRUE(path_has_extension(zip, "zip"));
    TEST_ASSERT_FALSE(path_has_extension(text, "zip"));
    TEST_ASSERT_FALSE(path_has_extension(zip, "txt"));
    TEST_ASSERT_FALSE(path_has_extension(dir, "txt"));
    TEST_ASSERT_FALSE(path_has_extension(empty, "txt"));
    // clean up
    path_destroy_all(&text, &zip, &dir, &empty);
}

static void test_path_resolve(void) {
    // when
    Path resolved_a = path_resolve("test", "test_file.txt");
    Path resolved_b = path_resolve("test/", "test_file.txt");
    Path resolved_c = path_resolve("test","/test_file.txt");
    Path resolved_d = path_resolve("", "test_file.txt");
    Path resolved_e = path_resolve("test", "");
    // then
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(resolved_a));
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(resolved_b));
    TEST_ASSERT_EQUAL_STRING("/test_file.txt", string_data(resolved_c));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(resolved_d));
    TEST_ASSERT_EQUAL_STRING("test", string_data(resolved_e));
    // clean up
    path_destroy_all(&resolved_a, &resolved_b, &resolved_c, &resolved_d, &resolved_e);
}

static void test_path_normalize(void) {
    // when
    Path normalized_a = path_normalize("/root/test/./test_file.txt");
    Path normalized_b = path_normalize("/root/test/../test_file.txt");
    Path normalized_c = path_normalize("/root//test///test_file.txt");
    Path normalized_d = path_normalize("./test/test_file.txt");
    Path normalized_e = path_normalize("test/./test_file.txt");
    Path normalized_f = path_normalize("root/test/../../test_file.txt");
    Path normalized_g = path_normalize("/../../test_file.txt");
    Path normalized_h = path_normalize("");
    // then
    TEST_ASSERT_EQUAL_STRING("/root/test/test_file.txt", string_data(normalized_a));
    TEST_ASSERT_EQUAL_STRING("/root/test_file.txt", string_data(normalized_b));
    TEST_ASSERT_EQUAL_STRING("/root/test/test_file.txt", string_data(normalized_c));
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(normalized_d));
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(normalized_e));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(normalized_f));
    TEST_ASSERT_EQUAL_STRING("/test_file.txt", string_data(normalized_g));
    TEST_ASSERT_NULL(normalized_h);
    // clean up
    path_destroy_all(&normalized_a, &normalized_b, &normalized_c,
        &normalized_d, &normalized_e, &normalized_f, &normalized_g
    );
}

static void test_path_relativize(void) {
    // when
    Path relative_a = path_relativize("/root/test", "/root/test_file.txt");
    Path relative_b = path_relativize("/root/test/test_file.txt", "/root/test/test_image.txt");
    Path relative_c = path_relativize("/root/test", "/root/test/subdirectory");
    Path relative_d = path_relativize("/root/test/subdirectory", "/root/test");
    Path relative_e = path_relativize("/root/test", "/root/test");
    Path relative_f = path_relativize("/root/test/subdirectory", "/root/test_file.txt/subdirectory");
    Path relative_g = path_relativize("root/test", "root/test_file.txt");
    Path relative_h = path_relativize("root/test/subdirectory", "root/test_file.txt");
    Path relative_i = path_relativize("../../root/test", "../../root/test_file.txt");
    Path relative_j = path_relativize("/root/test", "root/test_file.txt");
    Path relative_k = path_relativize("root/test", "/root/test_file.txt");
    Path relative_l = path_relativize("", "/root/test_file.txt");
    // then
    TEST_ASSERT_EQUAL_STRING("../test_file.txt", string_data(relative_a));
    TEST_ASSERT_EQUAL_STRING("../test_image.txt", string_data(relative_b));
    TEST_ASSERT_EQUAL_STRING("subdirectory", string_data(relative_c));
    TEST_ASSERT_EQUAL_STRING("..", string_data(relative_d));
    TEST_ASSERT_EQUAL_STRING("", string_data(relative_e));
    TEST_ASSERT_EQUAL_STRING("../../test_file.txt/subdirectory", string_data(relative_f));
    TEST_ASSERT_EQUAL_STRING("../test_file.txt", string_data(relative_g));
    TEST_ASSERT_EQUAL_STRING("../../test_file.txt", string_data(relative_h));
    TEST_ASSERT_EQUAL_STRING("../test_file.txt", string_data(relative_i));
    TEST_ASSERT_NULL(relative_j);
    TEST_ASSERT_NULL(relative_k);
    TEST_ASSERT_NULL(relative_l);
    // clean up
    path_destroy_all(
        &relative_a, &relative_b, &relative_c, &relative_d,
        &relative_e, &relative_f, &relative_g, &relative_h,
        &relative_i
    );
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_file_create);
#ifdef __linux__
    RUN_TEST(test_file_create_all);
    RUN_TEST(test_file_list);
#endif
    RUN_TEST(test_file_exists);
#ifdef __linux__
    RUN_TEST(test_file_info);
#endif
    RUN_TEST(test_file_copy);
    RUN_TEST(test_file_move);
    RUN_TEST(test_file_delete);
    RUN_TEST(test_file_delete_if_exists);
#ifdef __linux__
    RUN_TEST(test_file_delete_all);
#endif

    RUN_TEST(test_file_open_temporary);
    RUN_TEST(test_file_open_in_memory);
    RUN_TEST(test_file_read_and_write_data);
    RUN_TEST(test_mem_file_read_and_write_data);
    RUN_TEST(test_file_read_and_write_char);
    RUN_TEST(test_mem_file_read_and_write_char);
    RUN_TEST(test_file_read_line_and_write_string);
    RUN_TEST(test_mem_file_read_line_and_write_string);
#ifdef __linux__
    RUN_TEST(test_file_truncate);
    RUN_TEST(test_mem_file_truncate);
#endif
    RUN_TEST(test_file_size);
    RUN_TEST(test_mem_file_size);
#ifdef __linux__
    RUN_TEST(test_file_lock);
    RUN_TEST(test_file_try_lock);
    RUN_TEST(test_file_lock_contention);
#endif

    RUN_TEST(test_path_file_name);
    RUN_TEST(test_path_extension);
    RUN_TEST(test_path_parent);
    RUN_TEST(test_path_root);
    RUN_TEST(test_path_depth);
    RUN_TEST(test_path_starts_with);
    RUN_TEST(test_path_ends_with);
    RUN_TEST(test_path_is_absolute);
    RUN_TEST(test_path_is_relative);
    RUN_TEST(test_path_is_root);
    RUN_TEST(test_path_has_extension);
    RUN_TEST(test_path_resolve);
    RUN_TEST(test_path_normalize);
    RUN_TEST(test_path_relativize);
    return UNITY_END();
}