#include <json.hpp>
#include "test.hpp"
#include <vector>

namespace {
    const std::string test_value = R"({
  "name": "Alex Rivera",
  "age": 31,
  "isActive": true,
  "middleName": null,
  "skills": ["JavaScript", "SQL", "JSON"],
  "address": {
    "city": "Minneapolis",
    "state": "MN",
    "zip": "55401"
  }
})";

    void test_insert () {
        simp::json t;
        std::vector<uint8_t> data(test_value.begin(), test_value.end());
        t.parse(data);
    }

}

int main () {
    test_insert();

    return 0;
}