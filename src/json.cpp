#include "json.hpp"
#include <memory>


std::span<uint8_t> simp::json::serialize () {

    return {};
}
bool simp::json::parse (std::span<uint8_t> data) {

    return true;
}
void simp::json::addMember (std::string key, std::string value) {
    json_map.insert(key, { value });
}
void simp::json::addMember (std::string key, int64_t value) {
    json_map.insert(key, { value });
}
void simp::json::addMember (std::string key, double value) {
    json_map.insert(key, { value });
}
void simp::json::addMember (std::string key, simp::json value) {
    auto ptr = std::make_shared<json>(value);
    json_map.insert(key, { ptr });
}

std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>> simp::json::getMember (std::string key){
    auto i = json_map.getValue(key);
    return i.value;
}