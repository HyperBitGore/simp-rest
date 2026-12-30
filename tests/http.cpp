
#include "http.hpp"
#include "test.hpp"
#include <string>

void test_google () {
    simp::http request("google.com", 80);
    request.addheaderpart("Connection", "close");
    TEST_ASSERT(request.send(simp::MODE::GET, "/") == simp::RESPONSE::OK);

    auto response = request.recv();
    const auto serialized = response.serialize();
    const std::string json(serialized.begin(), serialized.end());
    TEST_ASSERT(json.size() >= 2);
    TEST_ASSERT(json.front() == '{');
    TEST_ASSERT(json.back() == '}');
}

void test_listen () {
    constexpr int port = 39003;
    simp::http server("127.0.0.1", port);
    TEST_ASSERT(server.listen());

    simp::http client("127.0.0.1", port);
    const std::string request = R"({"message":"ping"})";
    client.setbody({request.begin(), request.end()});
    TEST_ASSERT(client.send(simp::MODE::POST, "/") == simp::RESPONSE::OK);

    auto peer = server.accept();
    TEST_ASSERT(std::get<std::string>(peer.recv().getMember("message")) == "ping");
    const std::string reply = R"({"message":"pong"})";
    peer.setbody({reply.begin(), reply.end()});
    TEST_ASSERT(peer.send(simp::RESPONSE::OK) == simp::RESPONSE::OK);
    TEST_ASSERT(std::get<std::string>(client.recv().getMember("message")) == "pong");
    client.close();
}

int main () {
    test_listen();
    test_google();
    return 0;
}