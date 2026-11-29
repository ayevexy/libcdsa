#include "util/file.h"

#include "core/array.h"
#include "core/string.h"

#include "unity.h"

static const char* file_name = "test_file.txt";

void setUp(void) {
    file_delete_if_exists(file_name);
    file_delete_if_exists("test_dir/file_1.txt");
    file_delete_if_exists("test_dir/file_2.txt");
    file_delete_if_exists("test_dir");
    file_delete_if_exists("source.txt");
    file_delete_if_exists("destination.txt");
}

void tearDown(void) {

}

static void test_file_create(void) {
    // when
    file_create(file_name);
    // then
    TEST_ASSERT_TRUE(file_exists(file_name));
    // clean up
    file_delete(file_name);
}

static void test_file_create_directory(void) {
    // when
    file_create_directory("test_dir");
    // then
    TEST_ASSERT_TRUE(file_exists("test_dir"));
    // clean up
    file_delete("test_dir");
}

static void test_file_list_directory(void) {
    // given
    file_create_directory("test_dir");
    file_create("test_dir/file_1.txt");
    file_create("test_dir/file_2.txt");
    // when
    Array(String) files = file_list_directory("test_dir");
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

static void test_file_open_temporary(void) {
    // when
    File* file = file_open_temporary();
    // then
    TEST_ASSERT_NOT_NULL(file);
    // clean up
    file_close(file);
}

static void test_file_read_and_write_data(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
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
    file_delete(file_name);
}

static void test_file_read_and_write_char(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    char self = file_write_char(file, 'a');
    file_rewind(file);
    // when
    char c = file_read_char(file);
    // then
    TEST_ASSERT_EQUAL('a', c);
    TEST_ASSERT_EQUAL('a', self);
    // clean up
    file_close(file);
    file_delete(file_name);
}

static void test_file_read_line_and_write_string(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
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
    file_delete(file_name);
}

#ifdef __linux__

static void test_file_truncate(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    file_rewind(file);
    // when
    file_truncate(file, 0);
    // then
    TEST_ASSERT_EQUAL(0, file_size(file));
    // clean up
    file_close(file);
    file_delete(file_name);
}

#endif

static void test_file_exists(void) {
    // given
    file_create(file_name);
    // then
    TEST_ASSERT_TRUE(file_exists(file_name));
    TEST_ASSERT_FALSE(file_exists("nonexistent.txt"));
    // clean up
    file_delete(file_name);
}

static void test_file_size(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    // when
    bytes size = file_size(file);
    // then
    TEST_ASSERT_EQUAL(13, size);
    // clean up
    file_close(file);
    file_delete(file_name);
}

#ifdef __linux__

static void test_file_info(void) {
    // given
    File* file = file_open(file_name, FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(file, "Hello World!\n");
    file_close(file);
    // when
    FileInfo file_metadata = file_info(file_name);
    // then
    TEST_ASSERT_EQUAL(13, file_metadata.size);
    TEST_ASSERT_TRUE(file_metadata.is_regular);
    TEST_ASSERT_FALSE(file_metadata.is_directory);
    TEST_ASSERT_FALSE(file_metadata.is_symbolic_link);
}

#endif

static void test_file_copy(void) {
    // given
    File* source = file_open("source.txt", FILE_READ | FILE_WRITE | FILE_TRUNCATE);
    file_write_string(source, "Hello World!\n");
    file_close(source);
    // when
    file_copy("source.txt", "destination.txt");
    // then
    File* destination = file_open("destination.txt", FILE_READ);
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
    const char* new_file_name = "new_file.txt";
    // and
    file_create(file_name);
    // when
    file_move(file_name, new_file_name);
    // then
    TEST_ASSERT_FALSE(file_exists(file_name));
    TEST_ASSERT_TRUE(file_exists(new_file_name));
    // clean up
    file_delete(new_file_name);
}

static void test_file_delete(void) {
    // given
    file_create(file_name);
    // when
    file_delete(file_name);
    // then
    TEST_ASSERT_FALSE(file_exists(file_name));
}

static void test_file_delete_if_exists(void) {
    // given
    file_create(file_name);
    // then
    TEST_ASSERT_TRUE(file_delete_if_exists(file_name));
    TEST_ASSERT_FALSE(file_delete_if_exists("nonexistent.txt"));
}

static void test_path_file_name(void) {
    // given
    Path path_a = path_ref("/root/test/test_file.txt");
    Path path_b = path_ref("/test/test_file.txt");
    Path path_c = path_ref("/test_file.txt");
    Path path_d = path_ref("");
    // when
    Path name_a = path_file_name(path_a);
    Path name_b = path_file_name(path_b);
    Path name_c = path_file_name(path_c);
    Path name_d = path_file_name(path_d);
    // then
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_a));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_b));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(name_c));
    TEST_ASSERT_NULL(string_data(name_d));
    // clean up
    path_destroy_all(&path_a, &path_b, &path_c, &path_d, &name_a, &name_b, &name_c);
}

static void test_path_extension(void) {
    // given
    Path path_a = path_ref("/root/test/test_file.txt");
    Path path_b = path_ref("/test/test_file.txt");
    Path path_c = path_ref("/test_file.txt");
    Path path_d = path_ref("");
    // when
    Path extension_a = path_extension(path_a);
    Path extension_b = path_extension(path_b);
    Path extension_c = path_extension(path_c);
    Path extension_d = path_extension(path_d);
    // then
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_a));
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_b));
    TEST_ASSERT_EQUAL_STRING("txt", string_data(extension_c));
    TEST_ASSERT_NULL(string_data(extension_d));
    // clean up
    path_destroy_all(&path_a, &path_b, &path_c, &path_d, &extension_a, &extension_b, &extension_c);
}

static void test_path_parent(void) {
    // given
    Path path_a = path_ref("/root/test/test_file.txt");
    Path path_b = path_ref("/test/test_file.txt");
    Path path_c = path_ref("/test_file.txt");
    Path path_d = path_ref("");
    // when
    Path parent_a = path_parent(path_a);
    Path parent_b = path_parent(path_b);
    Path parent_c = path_parent(path_c);
    Path parent_d = path_parent(path_d);
    // then
    TEST_ASSERT_EQUAL_STRING("/root/test", string_data(parent_a));
    TEST_ASSERT_EQUAL_STRING("/test", string_data(parent_b));
    TEST_ASSERT_EQUAL_STRING("/", string_data(parent_c));
    TEST_ASSERT_NULL(parent_d);
    // clean up
    path_destroy_all(&path_a, &path_b, &path_c, &path_d, &parent_a, &parent_b, &parent_c);
}

static void test_path_root(void) {
    // given
    Path path_a = path_ref("/root/test/test_file.txt");
    Path path_b = path_ref("/test/test_file.txt");
    Path path_c = path_ref("/test_file.txt");
    Path path_d = path_ref("");
    Path path_e = path_ref("root/test/test_file.txt");
    // when
    Path root_a = path_root(path_a);
    Path root_b = path_root(path_b);
    Path root_c = path_root(path_c);
    Path root_d = path_root(path_d);
    Path root_e = path_root(path_e);
    // then
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_a));
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_b));
    TEST_ASSERT_EQUAL_STRING("/", string_data(root_c));
    TEST_ASSERT_NULL(root_d);
    TEST_ASSERT_EQUAL_STRING("root", string_data(root_e));
    // clean up
    path_destroy_all(&path_a, &path_b, &path_c, &path_d, &path_e, &root_a, &root_b, &root_c, &root_e);
}

static void test_path_depth(void) {
    // given
    Path path_a = path_ref("/root/test/test_file.txt");
    Path path_b = path_ref("/test/test_file.txt");
    Path path_c = path_ref("/test_file.txt");
    Path path_d = path_ref("");
    Path path_e = path_ref("root/test/test_file.txt");
    // when
    int depth_a = path_depth(path_a);
    int depth_b = path_depth(path_b);
    int depth_c = path_depth(path_c);
    int depth_d = path_depth(path_d);
    int depth_e = path_depth(path_e);
    // then
    TEST_ASSERT_EQUAL(3, depth_a);
    TEST_ASSERT_EQUAL(2, depth_b);
    TEST_ASSERT_EQUAL(1, depth_c);
    TEST_ASSERT_EQUAL(0, depth_d);
    TEST_ASSERT_EQUAL(3, depth_e);
    // clean up
    path_destroy_all(&path_a, &path_b, &path_c, &path_d, &path_e);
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
    // given
    Path path_a = path_ref("test");
    Path path_b = path_ref("test_file.txt");
    Path path_c = path_ref("test/");
    Path path_d = path_ref("/test_file.txt");
    Path path_e = path_ref("");
    // when
    Path resolved_a = path_resolve(path_a, path_b);
    Path resolved_b = path_resolve(path_c, path_b);
    Path resolved_c = path_resolve(path_a, path_d);
    Path resolved_d = path_resolve(path_e, path_b);
    Path resolved_e = path_resolve(path_a, path_e);
    // then
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(resolved_a));
    TEST_ASSERT_EQUAL_STRING("test/test_file.txt", string_data(resolved_b));
    TEST_ASSERT_EQUAL_STRING("/test_file.txt", string_data(resolved_c));
    TEST_ASSERT_EQUAL_STRING("test_file.txt", string_data(resolved_d));
    TEST_ASSERT_EQUAL_STRING("test", string_data(resolved_e));
    // clean up
    path_destroy_all(
        &path_a, &path_b, &path_c, &path_d, &path_e,
        &resolved_a, &resolved_b, &resolved_c,
        &resolved_d, &resolved_e
    );
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_file_create);
    RUN_TEST(test_file_create_directory);
    RUN_TEST(test_file_list_directory);
    RUN_TEST(test_file_open_temporary);
    RUN_TEST(test_file_read_and_write_data);
    RUN_TEST(test_file_read_and_write_char);
    RUN_TEST(test_file_read_line_and_write_string);
#ifdef __linux__
    RUN_TEST(test_file_truncate);
#endif
    RUN_TEST(test_file_exists);
    RUN_TEST(test_file_size);
#ifdef __linux__
    RUN_TEST(test_file_info);
#endif
    RUN_TEST(test_file_copy);
    RUN_TEST(test_file_move);
    RUN_TEST(test_file_delete);
    RUN_TEST(test_file_delete_if_exists);

    RUN_TEST(test_path_file_name);
    RUN_TEST(test_path_extension);
    RUN_TEST(test_path_parent);
    RUN_TEST(test_path_root);
    RUN_TEST(test_path_depth);
    RUN_TEST(test_path_is_absolute);
    RUN_TEST(test_path_is_relative);
    RUN_TEST(test_path_is_root);
    RUN_TEST(test_path_has_extension);
    RUN_TEST(test_path_resolve);
    return UNITY_END();
}