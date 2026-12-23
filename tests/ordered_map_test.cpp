#include "test.hpp"
#include <ordered_map.hpp>
#include <random>
#include <unordered_set>
#include <vector>

namespace {
constexpr std::string value_test = "good value";
constexpr std::string value_test2 = "good";
constexpr std::string value_test3 = "value";
void test_insert () {
    simp::ordered_map<std::string, std::string> map;
    map.insert("f1", value_test);
    std::string out = map.getValue("f1");
    TEST_ASSERT(out == value_test);
    bool in = map.insert("f1", value_test);
    TEST_ASSERT(in == false);
}
void test_set_key_value () {
    simp::ordered_map<std::string, std::string> map;
    map.insert("f1", value_test);
    TEST_ASSERT(map.setKeyValue("f1", value_test2));
    TEST_ASSERT(map.getValue("f1") == value_test2);
    TEST_ASSERT(!map.setKeyValue("missing", value_test3));
}
void test_order () {
    simp::ordered_map<std::string, std::string> map;
    map.insert("f1", value_test);
    map.insert("f2", value_test2);
    map.insert("f3", value_test3);
    auto vec = map.getOrderedValues();
    TEST_ASSERT(vec[0].first == "f1" && vec[0].second == value_test);
    TEST_ASSERT(vec[1].first == "f2" && vec[1].second == value_test2);
    TEST_ASSERT(vec[2].first == "f3" && vec[2].second == value_test3);
    
}
void test_random_order () {
    simp::ordered_map<std::string, std::string> map;
    std::mt19937 generator(12345);
    std::uniform_int_distribution<int> distribution(0, 999999);
    std::unordered_set<std::string> keys;
    std::vector<std::pair<std::string, std::string>> expected;

    while (expected.size() < 100) {
        std::string key = "key" + std::to_string(distribution(generator));
        if (!keys.insert(key).second) {
            continue;
        }
        std::string value = "value" + std::to_string(distribution(generator));
        map.insert(key, value);
        expected.push_back({key, value});
    }

    auto actual = map.getOrderedValues();
    TEST_ASSERT(actual == expected);
}
}
int main () {
    test_insert();
    test_set_key_value();
    test_order();
    test_random_order();
    return 0;
}