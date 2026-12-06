#include "util/ipc.h"

#ifdef __linux__

#include "core/string.h"
#include "core/system.h"

#include "unity.h"

void setUp(void) {

}

void tearDown(void) {

}

static void test_pipe_unidirectional_communication(void) {
    // given
    Pipe output = pipe_create();
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
       .command = (const char*[]) { "echo", "Hello from child!", nullptr },
       .inherit_environment = true,
       .output = output.write
   });
    // and
    pipe_close_write(&output);
    // then
    String string = pipe_read_line(&output);
    TEST_ASSERT_EQUAL_STRING("Hello from child!\n", string_data(string));
    // clean up
    pipe_close(&output);
    string_destroy(&string);
    system_process_wait(pid);
    process_id_destroy(&pid);
}

static void test_pipe_bidirectional_communication(void) {
    // given
    Pipe input = pipe_create();
    Pipe output = pipe_create();
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) { "cat", nullptr },
        .inherit_environment = true,
        .input = input.read,
        .output = output.write
    });
    // and
    pipe_close_read(&input);
    pipe_close_write(&output);
    // when
    pipe_write_string(&input, "Hello from parent!\n");
    pipe_close_write(&input);
    // then
    String string = pipe_read_line(&output);
    TEST_ASSERT_EQUAL_STRING("Hello from parent!\n", string_data(string));
    // clean up
    pipe_close(&input);
    pipe_close(&output);
    // and
    string_destroy(&string);
    system_process_wait(pid);
    process_id_destroy(&pid);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_pipe_unidirectional_communication);
    RUN_TEST(test_pipe_bidirectional_communication);
    return UNITY_END();
}

#endif