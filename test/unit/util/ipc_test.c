#include "util/ipc.h"

#ifdef __linux__

#include "core/string.h"
#include "core/file.h"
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

static void test_named_pipe_unidirectional_communication(void) {
    // given
    named_pipe_create("/tmp/output-pipe");
    // when
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "sh", "-c",
            "echo 'Hello from child!' > /tmp/output-pipe",
            nullptr
        },
        .inherit_environment = true
    });
    // and
    NamedPipe output = named_pipe_open("/tmp/output-pipe", NAMED_PIPE_READ);
    // then
    String string = named_pipe_read_line(&output);
    TEST_ASSERT_EQUAL_STRING("Hello from child!\n", string_data(string));
    // clean up
    named_pipe_close(&output);
    string_destroy(&string);
    // and
    system_process_wait(pid);
    process_id_destroy(&pid);
    // and
    named_pipe_destroy("/tmp/output-pipe");
}

static void test_named_pipe_bidirectional_communication(void) {
    // given
    named_pipe_create("/tmp/input-pipe");
    named_pipe_create("/tmp/output-pipe");
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "sh", "-c",
            "read message < /tmp/input-pipe && echo \"Received: $message\" > /tmp/output-pipe",
            nullptr
        },
        .inherit_environment = true
    });

    // when
    NamedPipe input = named_pipe_open("/tmp/input-pipe", NAMED_PIPE_WRITE);
    // and
    named_pipe_write_string(&input, "Hello from parent!\n");
    // and
    named_pipe_close(&input);
    // and
    NamedPipe output = named_pipe_open("/tmp/output-pipe", NAMED_PIPE_READ);
    // and
    String string = named_pipe_read_line(&output);
    // and
    named_pipe_close(&output);

    // then
    TEST_ASSERT_EQUAL_STRING("Received: Hello from parent!\n", string_data(string));

    // clean up
    string_destroy(&string);
    // and
    system_process_wait(pid);
    process_id_destroy(&pid);
    // and
    named_pipe_destroy("/tmp/input-pipe");
    named_pipe_destroy("/tmp/output-pipe");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_pipe_unidirectional_communication);
    RUN_TEST(test_pipe_bidirectional_communication);
    RUN_TEST(test_named_pipe_unidirectional_communication);
    RUN_TEST(test_named_pipe_bidirectional_communication);
    return UNITY_END();
}

#endif