#include <json.hpp>
#include "test.hpp"
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
    simp::json parse (std::string_view input) {
        std::vector<uint8_t> data(input.begin(), input.end());
        simp::json object;
        TEST_ASSERT(object.parse(data));
        return object;
    }

    std::string serialized (simp::json& object) {
        auto bytes = object.serialize();
        return {bytes.begin(), bytes.end()};
    }

    void test_parse_members () {
        auto object = parse(R"({"name":"Alex","age":31,"active":true,"address":{"city":"Minneapolis","ratio":0.125,"open":false}})");
        TEST_ASSERT(std::get<std::string>(object.getMember("name")) == "Alex");
        TEST_ASSERT(std::get<int64_t>(object.getMember("age")) == 31);
        TEST_ASSERT(std::get<bool>(object.getMember("active")));
        auto address = std::get<std::shared_ptr<simp::json>>(object.getMember("address"));
        TEST_ASSERT(address);
        TEST_ASSERT(std::get<std::string>(address->getMember("city")) == "Minneapolis");
        TEST_ASSERT(std::get<double>(address->getMember("ratio")) == 0.125);
        TEST_ASSERT(!std::get<bool>(address->getMember("open")));
    }

    void test_serialize () {
        simp::json object;
        TEST_ASSERT(serialized(object) == "{}");
        object.addMember("", int64_t{-42});
        object.addMember("a\"b", std::string("x\\\n\0", 4) + "\b\f\r\t\"");
        simp::json nested;
        nested.addMember("active", false);
        nested.addMember("ratio", 0.125);
        object.addMember("child", nested);
        TEST_ASSERT(serialized(object) == R"({
  "": -42,
  "a\"b": "x\\\n\u0000\b\f\r\t\"",
  "child": {
    "active": false,
    "ratio": 0.125
  }
})");

    }

    void test_arrays () {
        auto arrays = parse(R"({"items":["a", "", " b "],"empty":[]})");
        TEST_ASSERT(serialized(arrays) == R"({
  "items": [
    "a",
    "",
    " b "
  ],
  "empty": []
})");

    }

    void test_non_finite_numbers () {
        const auto infinity = std::numeric_limits<double>::infinity();
        for (double value : {infinity, -infinity, std::numeric_limits<double>::quiet_NaN()}) {
            simp::json object;
            object.addMember("invalid", value);
            bool rejected = false;
            try {
                object.serialize();
            } catch (const std::domain_error&) {
                rejected = true;
            }
            TEST_ASSERT(rejected);
        }
    }

    void test_index () {
        simp::json object;
        TEST_ASSERT(std::get<std::string>(object.getMember("missing")).empty());
        TEST_ASSERT(serialized(object) == "{}");
        auto& first = object["first"];
        TEST_ASSERT(std::get<std::string>(first).empty());
        object["second"] = "text";
        TEST_ASSERT(std::get<std::string>(object.getMember("second")) == "text");
        first = 42;
        object["second"] = true;
        TEST_ASSERT(std::get<int64_t>(object["first"]) == 42);
        TEST_ASSERT(serialized(object) == "{\n  \"first\": 42,\n  \"second\": true\n}");
    }

}

int main () {
    test_parse_members();
    test_serialize();
    test_arrays();
    test_non_finite_numbers();
    test_index();

    return 0;
}