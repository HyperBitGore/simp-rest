#include <simp-rest.hpp>
#include "http.hpp"
#include "json.hpp"
#include "test.hpp"
#include <chrono>
#include <latch>
#include <thread>
#include <unistd.h>

void testListen () {
    const int port = 40000 + (getpid() % 20000);
    simp::http_server server;
    bool listening = false;
    server.addHttpHandler("/", [] (simp::http req, simp::json json) {
        req.send(simp::RESPONSE::OK);
    });
    std::thread listener([&] {
        listening = server.listen(port);
    });

    simp::http client("127.0.0.1", port);
    const std::string request = R"({"message":"ping"})";
    client.setbody({request.begin(), request.end()});
    TEST_ASSERT(client.send(simp::MODE::POST, "/") == simp::RESPONSE::OK);
    client.close();

    listener.join();
    TEST_ASSERT(listening);
}

void testPaths () {
    const int port = 40000 + (getpid() % 20000);
    simp::http_server server;
    bool listening = false;
    server.addHttpHandler("/hello", [] (simp::http req, simp::json json) {
        const std::string p = "ping";
        auto t = json.getMember("message");
        auto* message_value = std::get_if<std::string>(&t);
        TEST_ASSERT(message_value);
        TEST_ASSERT(*message_value == p);
        req.send(simp::RESPONSE::OK);
    });
    std::thread listener([&] {
        listening = server.listen(port);
    });

    simp::http client("127.0.0.1", port);
    const std::string request = R"({"message":"ping"})";
    client.setbody({request.begin(), request.end()});
    TEST_ASSERT(client.send(simp::MODE::POST, "/hello") == simp::RESPONSE::OK);
    client.close();
    
    listener.join();
    TEST_ASSERT(listening);
}

void testMulti () {
    const int port = 40001 + (getpid() % 20000);
    constexpr int requests = 5;
    simp::http_server server;
    std::latch quit_called(1);
    int handled = 0;
    server.addHttpHandler("/hello", [&] (simp::http, simp::json) {
        if (++handled == requests) quit_called.wait();
    });
    std::thread listener([&] {
        for (int i = 0; i < requests; ++i)
            TEST_ASSERT(server.listen(port + i));
        TEST_ASSERT(!server.listen(port + requests));
    });
    for (int i = 0; i < requests; ++i) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        for (;;) {
            simp::http client("127.0.0.1", port + i);
            client.setbody({'{', '}'});
            try {
                TEST_ASSERT(client.send(simp::MODE::POST, "/hello") == simp::RESPONSE::OK);
                break;
            } catch (const std::system_error& e) {
                if (e.code() != std::errc::connection_refused ||
                    std::chrono::steady_clock::now() >= deadline) throw;
                std::this_thread::yield();
            }
        }
    }
    server.quit();
    quit_called.count_down();
    listener.join();
    TEST_ASSERT(handled == requests);
}

int main () {
    testListen();
    testPaths();
    testMulti();
    return 0;
}