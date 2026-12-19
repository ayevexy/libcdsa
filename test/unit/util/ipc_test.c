#include "util/ipc.h"

#ifdef __linux__

#include "core/errors.h"
#include "core/string.h"
#include "core/file.h"
#include "core/system.h"

#include "unity.h"

void setUp(void) {
    file_delete_if_exists("/tmp/unix-socket");
    file_delete_if_exists("/tmp/memory.bin");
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
    file_delete("/tmp/output-pipe");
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
    file_delete("/tmp/input-pipe");
    file_delete("/tmp/output-pipe");
}

static void test_unix_socket_server_to_client_communication(void) {
    // given
    UnixSocket server = unix_socket_create();
    // and
    unix_socket_bind(&server, "/tmp/unix-socket");
    unix_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_UNIX);"
                "client.connect('/tmp/unix-socket');"
                "message = client.recv(256);"
                "client.sendall(message);"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    UnixSocket connection = unix_socket_accept(&server);
    // and
    unix_socket_write_string(&connection, "Hello World!\n");
    // and
    String message = unix_socket_read_line(&connection);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(message));
    // and
    system_process_wait(pid);
    // cleanup
    string_destroy(&message);
    unix_socket_close(&connection);
    unix_socket_close(&server);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_unix_socket_client_to_server_communication(void) {
    // given
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "server = socket.socket(socket.AF_UNIX);"
                "server.bind('/tmp/unix-socket');"
                "server.listen(1);"
                "connection, _ = server.accept();"
                "message = connection.recv(256);"
                "connection.sendall(message);"
                "connection.close();"
                "server.close()",
            nullptr
        },
        .inherit_environment = true
    });
    system_thread_sleep(100);
    // and
    UnixSocket client = unix_socket_create();
    // when
    unix_socket_connect(&client, "/tmp/unix-socket");
    // and
    unix_socket_write_string(&client, "Hello World!\n");
    // and
    String message = unix_socket_read_line(&client);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(message));
    // and
    system_process_wait(pid);
    // cleanup
    string_destroy(&message);
    unix_socket_close(&client);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_unix_socket_server_to_client_nonblocking_communication(void) {
    // given
    UnixSocket server = unix_socket_create();
    // and
    unix_socket_set_mode(&server, SOCKET_NONBLOCKING);
    // and
    unix_socket_bind(&server, "/tmp/unix-socket");
    unix_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_UNIX);"
                "client.connect('/tmp/unix-socket');"
                "message = client.recv(256);"
                "client.sendall(message);"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    UnixSocket connection = unix_socket_accept(&server);
    while (connection.status == SOCKET_IDLE) {
        system_thread_sleep(10);
        connection = unix_socket_accept(&server);
    }
    TEST_ASSERT_EQUAL(SOCKET_CONNECTED, connection.status);
    // and
    constexpr char output[] = "Hello World!\n";
    for (bytes written = 0; written < sizeof(output) - 1;) {
        system_thread_sleep(10);
        written += unix_socket_write(&connection, output + written, sizeof(output) - 1 - written);
    }
    // and
    char input[64] = {};
    for (bytes read = 0; read < sizeof(output) - 1;) {
        system_thread_sleep(10);
        read += unix_socket_read(&connection, input + read, sizeof(output) - 1 - read);
    }
    // then
    TEST_ASSERT_EQUAL_STRING(output, input);
    // and
    system_process_wait(pid);
    // cleanup
    unix_socket_close(&connection);
    unix_socket_close(&server);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_unix_socket_client_to_server_nonblocking_communication(void) {
    // given
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket, time;"
                "server = socket.socket(socket.AF_UNIX);"
                "server.bind('/tmp/unix-socket');"
                "server.listen(1);"
                "connection, _ = server.accept();"
                "message = connection.recv(256);"
                "connection.sendall(message);"
                "connection.close();"
                "server.close()",
            nullptr
        },
        .inherit_environment = true
    });
    system_thread_sleep(100);
    // and
    UnixSocket client = unix_socket_create();
    // and
    unix_socket_set_mode(&client, SOCKET_NONBLOCKING);
    // and
    bool connected = unix_socket_connect(&client, "/tmp/unix-socket");
    while (!connected) {
        system_thread_sleep(10);
        connected = unix_socket_check_connection(&client);
    }
    TEST_ASSERT_EQUAL(SOCKET_CONNECTED, client.status);
    // and
    constexpr char output[] = "Hello World!\n";
    for (intsize written = 0; written < (intsize) sizeof(output) - 1;) {
        system_thread_sleep(10);
        written += unix_socket_write(&client, output + written, sizeof(output) - 1 - written);
    }
    // and
    char input[64] = {};
    for (intsize read = 0; read < (intsize) sizeof(output) - 1;) {
        system_thread_sleep(10);
        read += unix_socket_read(&client, input + read, sizeof(output) - 1 - read);
    }
    // then
    TEST_ASSERT_EQUAL_STRING(output, input);
    // and
    system_process_wait(pid);
    // cleanup
    unix_socket_close(&client);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_unix_socket_shutdown_write(void) {
    // given
    UnixSocket server = unix_socket_create();
    // and
    unix_socket_bind(&server, "/tmp/unix-socket");
    unix_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_UNIX);"
                "client.connect('/tmp/unix-socket');"
                "assert client.recv(256) == b'';"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    UnixSocket connection = unix_socket_accept(&server);
    // and
    unix_socket_shutdown(&connection, SOCKET_SHUTDOWN_WRITE);
    // then
    TEST_ASSERT_EQUAL(0, unix_socket_write_string(&connection, "Hello World!\n"));
    // and
    system_process_wait(pid);
    // clean up
    unix_socket_close(&connection);
    unix_socket_close(&server);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_unix_socket_shutdown_read(void) {
    // given
    UnixSocket server = unix_socket_create();
    // and
    unix_socket_bind(&server, "/tmp/unix-socket");
    unix_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_UNIX);"
                "client.connect('/tmp/unix-socket');"
                "client.sendall(b'Hello World!\\n');"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    UnixSocket connection = unix_socket_accept(&server);
    // and
    unix_socket_shutdown(&connection, SOCKET_SHUTDOWN_READ);
    // then
    TEST_ASSERT_NULL(unix_socket_read_line(&connection));
    // and
    system_process_wait(pid);
    // clean up
    unix_socket_close(&connection);
    unix_socket_close(&server);
    process_id_destroy(&pid);
    file_delete("/tmp/unix-socket");
}

static void test_network_socket_server_to_client_communication(void) {
    // given
    NetworkSocket server = network_socket_create();
    // and
    network_socket_apply_options((server.options.reuse_address = true, &server));
    // and
    network_socket_bind(&server, "127.0.0.1", 8080);
    network_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "client.connect(('127.0.0.1', 8080));"
                "message = client.recv(256);"
                "client.sendall(message);"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    NetworkSocket connection = network_socket_accept(&server);
    // and
    network_socket_write_string(&connection, "Hello World!\n");
    // and
    String message = network_socket_read_line(&connection);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(message));
    // and
    system_process_wait(pid);
    // cleanup
    string_destroy(&message);
    network_socket_close(&connection);
    network_socket_close(&server);
    process_id_destroy(&pid);
}

static void test_network_socket_client_to_server_communication(void) {
    // given
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "server = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1);"
                "server.bind(('127.0.0.1', 8080));"
                "server.listen(1);"
                "connection, _ = server.accept();"
                "message = connection.recv(256);"
                "connection.sendall(message);"
                "connection.close();"
                "server.close()",
            nullptr
        },
        .inherit_environment = true
    });
    system_thread_sleep(100);
    // and
    NetworkSocket client = network_socket_create();
    // when
    network_socket_connect(&client, "127.0.0.1", 8080);
    // and
    network_socket_write_string(&client, "Hello World!\n");
    // and
    String message = network_socket_read_line(&client);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!\n", string_data(message));
    // and
    system_process_wait(pid);
    // cleanup
    string_destroy(&message);
    network_socket_close(&client);
    process_id_destroy(&pid);
}

static void test_network_socket_server_to_client_nonblocking_communication(void) {
    // given
    NetworkSocket server = network_socket_create();
    // and
    network_socket_set_mode(&server, SOCKET_NONBLOCKING);
    // and
    network_socket_apply_options((server.options.reuse_address = true, &server));
    // and
    network_socket_bind(&server, "127.0.0.1", 8080);
    network_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "client.connect(('127.0.0.1', 8080));"
                "message = client.recv(256);"
                "client.sendall(message);"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    NetworkSocket connection = network_socket_accept(&server);
    while (connection.status == SOCKET_IDLE) {
        system_thread_sleep(10);
        connection = network_socket_accept(&server);
    }
    TEST_ASSERT_EQUAL(SOCKET_CONNECTED, connection.status);
    // and
    constexpr char output[] = "Hello World!\n";
    for (bytes written = 0; written < sizeof(output) - 1;) {
        system_thread_sleep(10);
        written += network_socket_write(&connection, output + written, sizeof(output) - 1 - written);
    }
    // and
    char input[64] = {};
    for (bytes read = 0; read < sizeof(output) - 1;) {
        system_thread_sleep(10);
        read += network_socket_read(&connection, input + read, sizeof(output) - 1 - read);
    }
    // then
    TEST_ASSERT_EQUAL_STRING(output, input);
    // and
    system_process_wait(pid);
    // cleanup
    network_socket_close(&connection);
    network_socket_close(&server);
    process_id_destroy(&pid);
}

static void test_network_socket_client_to_server_nonblocking_communication(void) {
    // given
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket, time;"
                "server = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1);"
                "server.bind(('127.0.0.1', 8080));"
                "server.listen(1);"
                "connection, _ = server.accept();"
                "message = connection.recv(256);"
                "connection.sendall(message);"
                "connection.close();"
                "server.close()",
            nullptr
        },
        .inherit_environment = true
    });
    system_thread_sleep(100);
    // and
    NetworkSocket client = network_socket_create();
    // and
    network_socket_set_mode(&client, SOCKET_NONBLOCKING);
    // and
    bool connected = network_socket_connect(&client, "127.0.0.1", 8080);
    while (!connected) {
        system_thread_sleep(10);
        connected = network_socket_check_connection(&client);
    }
    TEST_ASSERT_EQUAL(SOCKET_CONNECTED, client.status);
    // and
    constexpr char output[] = "Hello World!\n";
    for (intsize written = 0; written < (intsize) sizeof(output) - 1;) {
        system_thread_sleep(10);
        written += network_socket_write(&client, output + written, sizeof(output) - 1 - written);
    }
    // and
    char input[64] = {};
    for (intsize read = 0; read < (intsize) sizeof(output) - 1;) {
        system_thread_sleep(10);
        read += network_socket_read(&client, input + read, sizeof(output) - 1 - read);
    }
    // then
    TEST_ASSERT_EQUAL_STRING(output, input);
    // and
    system_process_wait(pid);
    // cleanup
    network_socket_close(&client);
    process_id_destroy(&pid);
}

static void test_network_socket_shutdown_write(void) {
    // given
    NetworkSocket server = network_socket_create();
    // and
    network_socket_apply_options((server.options.reuse_address = true, &server));
    // and
    network_socket_bind(&server, "127.0.0.1", 8080);
    network_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "client.connect(('127.0.0.1', 8080));"
                "assert client.recv(256) == b'';"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    NetworkSocket connection = network_socket_accept(&server);
    // and
    network_socket_shutdown(&connection, SOCKET_SHUTDOWN_WRITE);
    // then
    TEST_ASSERT_EQUAL(0, network_socket_write_string(&connection, "Hello World!\n"));
    // and
    system_process_wait(pid);
    // cleanup
    network_socket_close(&connection);
    network_socket_close(&server);
    process_id_destroy(&pid);
}

static void test_network_socket_shutdown_read(void) {
    // given
    NetworkSocket server = network_socket_create();
    // and
    network_socket_apply_options((server.options.reuse_address = true, &server));
    // and
    network_socket_bind(&server, "127.0.0.1", 8080);
    network_socket_listen(&server);
    // and
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import socket;"
                "client = socket.socket(socket.AF_INET, socket.SOCK_STREAM);"
                "client.connect(('127.0.0.1', 8080));"
                "client.sendall(b'Hello World!\\n');"
                "client.close()",
            nullptr
        },
        .inherit_environment = true
    });
    // when
    NetworkSocket connection = network_socket_accept(&server);
    // and
    network_socket_shutdown(&connection, SOCKET_SHUTDOWN_READ);
    // then
    TEST_ASSERT_NULL(network_socket_read_line(&connection));
    // and
    system_process_wait(pid);
    // cleanup
    network_socket_close(&connection);
    network_socket_close(&server);
    process_id_destroy(&pid);
}

static void test_shared_memory_communication(void) {
    // given
    SharedMemory shared_memory = shared_memory_create("/tmp/memory.bin", 1024);
    // when
    ProcessId* pid = system_process_create(&(ProcessOptions) {
        .command = (const char*[]) {
            "python3", "-c",
                "import mmap\n"
                "with open('/tmp/memory.bin', 'r+b') as file:\n"
                "   with mmap.mmap(file.fileno(), 1024) as memory:\n"
                "       memory[0:12] = b'Hello World!'\n",
            nullptr
        },
        .inherit_environment = true
    });
    // and
    system_process_wait(pid);
    // then
    TEST_ASSERT_EQUAL_STRING("Hello World!", shared_memory.data);
    TEST_ASSERT_EQUAL(1024, shared_memory.size);
    // clean up
    shared_memory_close(&shared_memory);
    process_id_destroy(&pid);
    file_delete("/tmp/memory.bin");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_pipe_unidirectional_communication);
    RUN_TEST(test_pipe_bidirectional_communication);
    RUN_TEST(test_named_pipe_unidirectional_communication);
    RUN_TEST(test_named_pipe_bidirectional_communication);
    RUN_TEST(test_unix_socket_server_to_client_communication);
    RUN_TEST(test_unix_socket_client_to_server_communication);
    RUN_TEST(test_unix_socket_server_to_client_nonblocking_communication);
    RUN_TEST(test_unix_socket_client_to_server_nonblocking_communication);
    RUN_TEST(test_unix_socket_shutdown_write);
    RUN_TEST(test_unix_socket_shutdown_read);
    RUN_TEST(test_network_socket_server_to_client_communication);
    RUN_TEST(test_network_socket_client_to_server_communication);
    RUN_TEST(test_network_socket_server_to_client_nonblocking_communication);
    RUN_TEST(test_network_socket_client_to_server_nonblocking_communication);
    RUN_TEST(test_network_socket_shutdown_write);
    RUN_TEST(test_network_socket_shutdown_read);
    RUN_TEST(test_shared_memory_communication);
    return UNITY_END();
}

#endif