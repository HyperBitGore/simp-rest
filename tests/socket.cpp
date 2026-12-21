#include "socket.hpp"

#include <array>
#include <cassert>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

#define TEST_ASSERT(condition) \
    do { \
        const bool passed = static_cast<bool>(condition); \
        std::cout << (passed ? "[PASS] " : "[FAIL] ") << #condition << '\n'; \
        assert(passed); \
    } while (false)

namespace {
    constexpr char loopback[] = "127.0.0.1";
    constexpr int tcp_port = 39001;
    constexpr int udp_port = 39002;

    void test_socket_options () {
        simp::tcp_socket socket(loopback, tcp_port);

        TEST_ASSERT(socket.set_option(simp::SOCKET_OPTIONS::REUSE_ADDR, 1));

        struct linger configured{1, 0};
        TEST_ASSERT(socket.set_option(simp::SOCKET_OPTIONS::LINGER, configured));

        struct linger actual{};
        TEST_ASSERT(socket.get_option(simp::SOCKET_OPTIONS::LINGER, actual));
        TEST_ASSERT(actual.l_onoff == configured.l_onoff);
        TEST_ASSERT(actual.l_linger == configured.l_linger);

        int reuse_addr = 0;
        TEST_ASSERT(socket.get_option(simp::SOCKET_OPTIONS::REUSE_ADDR, reuse_addr));
        TEST_ASSERT(reuse_addr == 1);
    }

    void test_tcp_connection () {
        simp::tcp_socket server(loopback, tcp_port);
        server.set_option(simp::SOCKET_OPTIONS::REUSE_ADDR, 1);
        TEST_ASSERT(server.bind());
        TEST_ASSERT(server.listen(1));

        std::exception_ptr client_error;
        std::thread client([&] {
            try {
                simp::tcp_socket socket(loopback, tcp_port);
                TEST_ASSERT(socket.connect());

                std::array<uint8_t, 4> request{'p', 'i', 'n', 'g'};
                TEST_ASSERT(socket.send(request) == request.size());

                std::array<uint8_t, 4> response{};
                TEST_ASSERT(socket.recv(response) == response.size());
                const std::array<uint8_t, 4> expected_response{'p', 'o', 'n', 'g'};
                TEST_ASSERT(response == expected_response);
            } catch (...) {
                client_error = std::current_exception();
            }
        });

        simp::tcp_socket connection = server.accept();
        std::array<uint8_t, 4> request{};
        TEST_ASSERT(connection.recv(request) == request.size());
        const std::array<uint8_t, 4> expected_request{'p', 'i', 'n', 'g'};
        TEST_ASSERT(request == expected_request);

        std::array<uint8_t, 4> response{'p', 'o', 'n', 'g'};
        TEST_ASSERT(connection.send(response) == response.size());

        client.join();
        if (client_error) {
            std::rethrow_exception(client_error);
        }
    }

    void test_udp_binding_and_transfer () {
        simp::udp_socket receiver(loopback, udp_port);
        TEST_ASSERT(receiver.bind());

        simp::udp_socket sender(loopback, udp_port);
        std::array<uint8_t, 4> message{'u', 'd', 'p', '!'};
        TEST_ASSERT(sender.send(message) == message.size());

        std::array<uint8_t, 4> received{};
        TEST_ASSERT(receiver.recv(received) == received.size());
        TEST_ASSERT(received == message);
    }

    void test_socket_closing () {
        {
            simp::udp_socket socket(loopback, udp_port);
            TEST_ASSERT(socket.bind());
        }

        simp::udp_socket replacement(loopback, udp_port);
        TEST_ASSERT(replacement.bind());
    }
}

int main () {
    test_socket_options();
    test_tcp_connection();
    test_udp_binding_and_transfer();
    test_socket_closing();
}
