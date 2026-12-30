#include <simp-rest.hpp>
#include "http.hpp"
#include "test.hpp"
#include <thread>
#include <unistd.h>

void testListen () {
    const int port = 40000 + (getpid() % 20000);
    simp::http_server server;
    bool listening = false;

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

int main () {
    testListen();
    testPaths();
    return 0;
}