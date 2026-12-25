
#include "http.hpp"
#include "test.hpp"

#include <string>

int main () {
    simp::http request("google.com", 80);
    request.addheaderpart("Connection", "close");
    TEST_ASSERT(request.send(simp::MODE::GET) == simp::RESPONSE::OK);

    auto response = request.recv();
    const auto serialized = response.serialize();
    const std::string json(serialized.begin(), serialized.end());
    TEST_ASSERT(json.size() >= 2);
    TEST_ASSERT(json.front() == '{');
    TEST_ASSERT(json.back() == '}');

    return 0;
}