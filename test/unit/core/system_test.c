#include "core/system.h"

#include "core/string.h"
#include "core/file.h"

#include "unity.h"

static FileStream* standard_output;

static FileStream* input;
static FileStream* output;
static FileStream* error;

void setUp(void) {
    if (!standard_output) standard_output = system_output();

    input = file_temp();
    output = file_temp();
    error = file_temp();

    system_change_input(input);
    system_change_output(output);
    system_change_error(error);
}

void tearDown(void) {
    file_close(input);
    file_close(output);
    file_close(error);
}

static void test_system_read(void) {
    // given
    file_write_char(input, 'a');
    file_rewind(input);
    // when
    char c = system_read();
    // then
    TEST_ASSERT_EQUAL('a', c);
}

static void test_system_read_line(void) {
    // given
    file_write_string(input, "Hello World!\n");
    file_rewind(input);
    // when
    String string = system_read_line();
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(string));
    // clean up
    string_destroy(&string);
}

static void test_system_write(void) {
    // when
    system_write("Hello World!");
    system_write("H%dll%d W%drld!", 3, 0, 0);
    file_rewind(output);
    // then
    String string = file_read_line(output);
    TEST_ASSERT_EQUAL_STRING("Hello World!H3ll0 W0rld!", string_data(string));
    // clean up
    string_destroy(&string);
}

static void test_system_write_line(void) {
    // when
    system_write_line("Hello World!");
    system_write_line("H%dll%d W%drld!", 3, 0, 0);
    file_rewind(output);
    // then
    String string = file_read_line(output);
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(string));
    string_destroy(&string);
    // and
    string = file_read_line(output);
    TEST_ASSERT_EQUAL_STRING("H3ll0 W0rld!\n", string_data(string));
    string_destroy(&string);
}

static void test_system_write_error(void) {
    // when
    system_write_error("Hello World!");
    system_write_error("H%dll%d W%drld!", 3, 0, 0);
    file_rewind(error);
    // then
    String string = file_read_line(error);
    TEST_ASSERT_EQUAL_STRING("Hello World!H3ll0 W0rld!", string_data(string));
    // clean up
    string_destroy(&string);
}

static void test_system_write_error_line(void) {
    // when
    system_write_error_line("Hello World!");
    system_write_error_line("H%dll%d W%drld!", 3, 0, 0);
    file_rewind(error);
    // then
    String string = file_read_line(error);
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(string));
    string_destroy(&string);
    // and
    string = file_read_line(error);
    TEST_ASSERT_EQUAL_STRING("H3ll0 W0rld!\n", string_data(string));
    string_destroy(&string);
}

#ifdef __linux__

static void test_system_environment(void) {
    // given
    system_environment_set("LIBCDSA_TEST_ENV", "0");
    // then
    TEST_ASSERT_EQUAL_STRING("0", system_environment_get("LIBCDSA_TEST_ENV"));
    TEST_ASSERT_TRUE(system_environment_contains("LIBCDSA_TEST_ENV"));
    // and
    system_environment_remove("LIBCDSA_TEST_ENV");
    TEST_ASSERT_NULL(system_environment_get("LIBCDSA_TEST_ENV"));
}

#endif

static void test_system_platform_info(void) {
    system_change_output(standard_output);
    system_write_line(system_platform_name());
    system_write_line(system_platform_version());
    system_write_line(system_platform_architecture());
    TEST_PASS();
}

#ifdef __linux__

#include <signal.h>

static void test_system_process_creation(void) {
    // when
    ProcessId* process_id = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) { "sh", "-c", "echo \"PWD=$PWD MY_VAR=$MY_VAR\"", nullptr },
        .directory = "/tmp",
        .environment = (const char*[]) { "MY_VAR=1",  nullptr },
        .inherit_environment = true,
        .input = system_input(),
        .output = system_output(),
        .error = system_error()
    });
    // and
    int exit_code = system_process_wait(process_id);
    // then
    TEST_ASSERT_NOT_NULL(process_id);
    TEST_ASSERT_EQUAL(0, exit_code);
    // and
    file_rewind(output);
    String string = file_read_line(output);
    // and
    TEST_ASSERT_EQUAL_STRING("PWD=/tmp MY_VAR=1\n", string_data(string));
    // clean up
    string_destroy(&string);
    process_id_destroy(&process_id);
}

static void test_system_process_is_alive(void) {
    // when
    ProcessId* process_id = system_process_start("sleep", "3");
    // then
    TEST_ASSERT_TRUE(system_process_is_alive(process_id));
    // and
    system_process_wait(process_id);
    // then
    TEST_ASSERT_FALSE(system_process_is_alive(process_id));
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_exit_code(void) {
    // when
    ProcessId* process_id = system_process_start("sh", "-c", "exit 42");
    // and
    system_process_wait(process_id);
    // then
    TEST_ASSERT_EQUAL(42, system_process_exit_code(process_id));
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_wait(void) {
    // when
    ProcessId* process_id = system_process_start("sh", "-c", "exit 42");
    // and
    int exit_code = system_process_wait(process_id);
    // then
    TEST_ASSERT_EQUAL(42, exit_code);
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_wait_timeout(void) {
    // given
    ProcessId* process_id = system_process_start("sleep", "3");
    // when
    bool timed_out = system_process_wait_timeout(process_id, 10);
    // then
    TEST_ASSERT_TRUE(timed_out);
    // and
    system_process_kill(process_id);
    system_process_wait(process_id);
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_wait_timeout_completed(void) {
    // given
    ProcessId* process_id = system_process_start("true");
    // when
    bool timed_out = system_process_wait_timeout(process_id, 1000);
    // then
    TEST_ASSERT_FALSE(timed_out);
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_terminate(void) {
    // when
    ProcessId* process_id = system_process_start("sleep", "3");
    // and
    system_process_terminate(process_id);
    // and
    int exit_code = system_process_wait(process_id);
    // then
    TEST_ASSERT_EQUAL(-SIGTERM, exit_code);
    // clean up
    process_id_destroy(&process_id);
}

static void test_system_process_kill(void) {
    // when
    ProcessId* process_id = system_process_start("sleep", "3");
    // and
    system_process_kill(process_id);
    // and
    int exit_code = system_process_wait(process_id);
    // then
    TEST_ASSERT_EQUAL(-SIGKILL, exit_code);
    // clean up
    process_id_destroy(&process_id);
}

static void test_process_id_new(void) {
    // given
    ProcessId* process_id = process_id_new(1);
    // then
    TEST_ASSERT_NOT_NULL(process_id);
    TEST_ASSERT_EQUAL(1, system_process_id(process_id));
    // clean up
    process_id_destroy(&process_id);
}

static void* count_to_ten(void* raw_counter) {
    int* counter = raw_counter;
    while (*counter < 10) {
        (*counter)++;
    }
    return counter;
}

static void test_system_thread_creation(void) {
    // given
    int counter = 0;
    // when
    ThreadId* thread_id = system_thread_create(count_to_ten, &counter);
    // and
    int* result = system_thread_join(thread_id);
    // then
    TEST_ASSERT_EQUAL(10, counter);
    TEST_ASSERT_EQUAL(10, *result);
    TEST_ASSERT_EQUAL_PTR(result, &counter);
    // clean up
    thread_id_destroy(&thread_id);
}

#include <stdatomic.h>

static void* increment(void* raw_counter) {
    atomic_int* counter = raw_counter;
    atomic_fetch_add(counter, 1);
    return counter;
}

static void test_system_thread_creation_multiple(void) {
    // given
    atomic_int counter = 0;
    // when
    ThreadId* thread_id_1 = system_thread_create(increment, &counter);
    ThreadId* thread_id_2 = system_thread_create(increment, &counter);
    ThreadId* thread_id_3 = system_thread_create(increment, &counter);
    // and
    system_thread_join(thread_id_1);
    system_thread_join(thread_id_2);
    system_thread_join(thread_id_3);
    // then
    TEST_ASSERT_EQUAL(3, counter);
    // clean up
    thread_id_destroy(&thread_id_1);
    thread_id_destroy(&thread_id_2);
    thread_id_destroy(&thread_id_3);
}

static void* count_to_ten_seconds(void* raw_counter) {
    int* counter = raw_counter;
    while (*counter < 10) {
        system_thread_sleep(1000);
        (*counter)++;
    }
    return counter;
}

static void test_system_thread_interrupt(void) {
    // given
    int counter = 0;
    // when
    ThreadId* thread_id = system_thread_create(count_to_ten_seconds, &counter);
    system_thread_sleep(100);
    // and
    system_thread_interrupt(thread_id);
    system_thread_join(thread_id);
    // then
    TEST_ASSERT_EQUAL(0, counter);
    // clean up
    thread_id_destroy(&thread_id);
}

static void* get_thread_id(void* argument) {
    *(uint64*) argument = system_thread_id(system_thread_current());
    return argument;
}

static void test_system_thread_id(void) {
    // given
    ThreadId* thread_id = system_thread_create(get_thread_id, &(uint64){});
    // when
    uint64* thread_id_value = system_thread_join(thread_id);
    // then
    TEST_ASSERT_EQUAL(1, system_thread_id(system_thread_current()));
    TEST_ASSERT_EQUAL(7, *thread_id_value);
    TEST_ASSERT_EQUAL(7, system_thread_id(thread_id));
    // clean up
    thread_id_destroy(&thread_id);
}

#endif

static void test_system_execute(void) {
    // when
    int exit_code = system_execute("echo \"Hello World!\"");
    // then
    TEST_ASSERT_EQUAL(0, exit_code);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_system_read);
    RUN_TEST(test_system_read_line);
    RUN_TEST(test_system_write);
    RUN_TEST(test_system_write_line);
    RUN_TEST(test_system_write_error);
    RUN_TEST(test_system_write_error_line);
#ifdef __linux__
    RUN_TEST(test_system_environment);
#endif
    RUN_TEST(test_system_platform_info);
#ifdef __linux__
    RUN_TEST(test_system_process_creation);
    RUN_TEST(test_system_process_is_alive);
    RUN_TEST(test_system_process_exit_code);
    RUN_TEST(test_system_process_wait);
    RUN_TEST(test_system_process_wait_timeout);
    RUN_TEST(test_system_process_wait_timeout_completed);
    RUN_TEST(test_system_process_terminate);
    RUN_TEST(test_system_process_kill);
    RUN_TEST(test_process_id_new);
    RUN_TEST(test_system_thread_creation);
    RUN_TEST(test_system_thread_creation_multiple);
    RUN_TEST(test_system_thread_interrupt);
    RUN_TEST(test_system_thread_id);
#endif
    RUN_TEST(test_system_execute);
    return UNITY_END();
}
