#include "json.hpp"
#include <cctype>
#include <charconv>
#include <cmath>
#include <memory>
#include <span>
#include <stdexcept>
#include <type_traits>

namespace {
    void writeString (std::string& out, const std::string& text) {
        constexpr char hex[] = "0123456789abcdef";
        out += '"';
        for (unsigned char c : text) {
            switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 15];
                } else {
                    out += static_cast<char>(c);
                }
            }
        }
        out += '"';
    }

    void newline (std::string& out, size_t depth) {
        out += '\n';
        out.append(depth * 2, ' ');
    }
}

void simp::json::writeObject (std::string& out, size_t depth) {
    out += '{';
    bool first = true;
    for (const auto& [key, value] : json_map.getOrderedValues()) {
        if (!first) out += ',';
        first = false;
        newline(out, depth + 1);
        writeString(out, key);
        out += ": ";
        writeValue(out, value, depth + 1);
    }
    if (!first) newline(out, depth);
    out += '}';
}

void simp::json::writeValue (std::string& out, const json_value& value, size_t depth) {
    std::visit([&](const auto& item) {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, std::string>) {
            writeString(out, item);
        } else if constexpr (std::is_same_v<T, bool>) {
            out += item ? "true" : "false";
        } else if constexpr (std::is_same_v<T, json_array>) {
            out += '[';
            for (size_t i = 0; i < item.size(); ++i) {
                if (i) out += ',';
                newline(out, depth + 1);
                writeValue(out, item[i], depth + 1);
            }
            if (!item.empty()) newline(out, depth);
            out += ']';
        } else if constexpr (std::is_same_v<T, std::shared_ptr<json>>) {
            item->writeObject(out, depth);
        } else {
            if constexpr (std::is_same_v<T, double>) {
                if (!std::isfinite(item)) throw std::domain_error("JSON requires finite numbers");
            }
            char digits[64];
            auto result = std::to_chars(digits, digits + sizeof(digits), item);
            out.append(digits, result.ptr);
        }
    }, value.value);
}

std::span<uint8_t> simp::json::serialize () {
    serialized.clear();
    writeObject(serialized, 0);
    return {reinterpret_cast<uint8_t*>(serialized.data()), serialized.size()};
}

std::string getNextQuotes (std::span<uint8_t> data, size_t* offset) {
     for (; *offset < data.size() && data[*offset] != '\"'; *offset += 1);
    *offset += 1;
    std::string key;
    for (; *offset < data.size() && data[*offset] != '\"'; *offset += 1) {
        key.push_back(data[*offset]);
    }
    return key;
}
// could probably switch to lookup table with functions that determine whether to exit loop?
enum class IDENTIFIER { CURLY, BRACKET, BOOL, NUM, QUOTE };
std::pair<IDENTIFIER, std::string> getNextValue (std::span<uint8_t> data, size_t* offset) {
    IDENTIFIER first_identifier;
    std::string value;
    for (; *offset < data.size() && data[*offset] != ':'; *offset += 1);
    for (; *offset < data.size(); *offset += 1) {
        if (data[*offset] == '{') {
            first_identifier = IDENTIFIER::CURLY;
            break;
        } else if (data[*offset] == '[') {
            first_identifier = IDENTIFIER::BRACKET;
            break;
        } else if (data[*offset] == '\"') {
            first_identifier = IDENTIFIER::QUOTE;
            break;
        } else if (std::isdigit(data[*offset])) {
            first_identifier = IDENTIFIER::NUM;
            break;
        } else if (std::isalpha(data[*offset])) {
            first_identifier = IDENTIFIER::BOOL;
            break;
        }
    }
    bool exit = false;
    size_t count = 1;
    if (first_identifier == IDENTIFIER::QUOTE || first_identifier == IDENTIFIER::BRACKET || first_identifier == IDENTIFIER::CURLY) {
        *offset += 1;
    }
    for (; *offset < data.size(); *offset += 1) {
        switch (first_identifier) {
            case IDENTIFIER::CURLY:
                if (data[*offset] == '}') {
                    count--;
                } else if (data[*offset] == '{') {
                    count++;
                }
                if (count == 0) {
                    exit = true;
                }
            break;
            case IDENTIFIER::BRACKET:
                if (data[*offset] == ']') {
                    count--;
                } else if (data[*offset] == ']') {
                    count++;
                }
                if (count == 0) {
                    exit = true;
                }
            break;
            case IDENTIFIER::BOOL:
                if (!std::isalpha(data[*offset])) {
                    exit = true;
                }
            break;
            case IDENTIFIER::NUM:
                if (!std::isdigit(data[*offset]) && data[*offset] != '.') {
                    exit = true;
                }
            break;
            case IDENTIFIER::QUOTE:
                if (data[*offset] == '\"') {
                    count--;
                } else if (data[*offset] == '\"') {
                    count++;
                }
                if (count == 0) {
                    exit = true;
                }
            break;
        }
        if (exit) {
            break;
        }
        value.push_back(data[*offset]);
    }
    return {first_identifier, value };
}

std::vector<simp::json::json_temp> simp::json::parseJson (std::span<uint8_t> data) {
    std::vector<simp::json::json_temp> out;
    size_t offset = 0;
    while (offset < data.size()) {
        std::string key = getNextQuotes(data, &offset);
        if (offset >= data.size()) break;
        auto [ident, value] = getNextValue(data, &offset);
        switch (ident) {
        case IDENTIFIER::CURLY:
            {
                std::vector<uint8_t> nested_data(value.begin(), value.end());
                auto v = parseJson(nested_data);
                out.push_back({ key, {v}});
            }
        break;
        case IDENTIFIER::BRACKET:
            {
                std::vector<json_temp::j_value> values;
                size_t start = 0;
                while (start <= value.size()) {
                    size_t end = value.find(',', start);
                    std::string item = value.substr(start, end - start);
                    const auto first = item.find_first_not_of(" \t\n\r");
                    const auto last = item.find_last_not_of(" \t\n\r");
                    if (first != std::string::npos) {
                        item = item.substr(first, last - first + 1);
                        if (item.size() >= 2 && item.front() == '"' && item.back() == '"') {
                            item = item.substr(1, item.size() - 2);
                        }
                        values.push_back(item);
                    }
                    if (end == std::string::npos) {
                        break;
                    }
                    start = end + 1;
                }
                out.push_back({key, {values}});
            }
        break;
        case IDENTIFIER::BOOL:
            out.push_back({ key, {(value == "true") ? true : false }});
        break;
        case IDENTIFIER::NUM:
            if (value.contains('.')) {
                out.push_back({key, {std::stod(value)} });
            } else {
                out.push_back({key, {std::stol(value)}});
            }
            break;
        case IDENTIFIER::QUOTE:
            out.push_back({key, {value}});
          break;
        }
        offset++;
    }

    return out;
}

bool simp::json::parse (std::span<uint8_t> data) {
    auto values = parseJson(data);
    auto add_values = [&](auto&& self, json& target, const json_temp_array& members) -> void {
        for (const auto& member : members) {
            std::visit([&](const auto& parsed) {
                using parsed_type = std::decay_t<decltype(parsed)>;
                if constexpr (std::is_same_v<parsed_type, json_temp::j_value>) {
                    std::visit([&](const auto& value) {
                        using value_type = std::decay_t<decltype(value)>;
                        if constexpr (std::is_same_v<value_type, json_temp_array>) {
                            json nested;
                            self(self, nested, value);
                            target.addMember(member.key, nested);
                        } else {
                            target.addMember(member.key, value);
                        }
                    }, parsed);
                } else {
                    json_array array;
                    for (const auto& value : parsed) {
                        std::visit([&](const auto& item) {
                            using item_type = std::decay_t<decltype(item)>;
                            if constexpr (std::is_same_v<item_type, json_temp_array>) {
                                auto nested = std::make_shared<json>();
                                self(self, *nested, item);
                                array.push_back({nested});
                            } else {
                                array.push_back({item});
                            }
                        }, value);
                    }
                    target.json_map.insert(member.key, {array});
                }
            }, member.value);
        }
    };
    add_values(add_values, *this, values);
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
void simp::json::addMember (std::string key, bool value) {
    json_map.insert(key, { value });
}
std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<simp::json::json_value>, bool> simp::json::getMember (std::string key){
    auto i = json_map.getValue(key);
    return i.value;
}