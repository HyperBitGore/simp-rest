#include "json.hpp"
#include <charconv>
#include <cctype>
#include <iostream>
#include <memory>
#include <span>


std::span<uint8_t> simp::json::serialize () {

    return {};
}

std::pair<std::string, std::string> readJsonLine (std::span<uint8_t> data, size_t* offset) {
    std::string key;
    size_t i = *offset;
    for (; i < data.size() && (data[i] != ':' && data[i] != '\n'); i++) {
        key.push_back(data[i]);
    }
    // this is shit, i hate this
    auto read_value = [&] (size_t& position, std::string& value) {
        std::string brackets;
        bool quoted = false;
        bool escaped = false;
        for (; position < data.size(); position++) {
            const uint8_t current = data[position];
            if (quoted) {
                value.push_back(current);
                if (escaped) {
                    escaped = false;
                } else if (current == '\\') {
                    escaped = true;
                } else if (current == '"') {
                    quoted = false;
                }
                continue;
            }
            if (current == '"') {
                quoted = true;
            } else if (current == '{' || current == '[') {
                brackets.push_back(current);
            } else if (current == '}' || current == ']') {
                if (!brackets.empty()) {
                    brackets.pop_back();
                }
            } else if (current == '\n' && brackets.empty()) {
                break;
            }
            value.push_back(current);
            if (brackets.empty() && (current == '}' || current == ']')) {
                break;
            }
        }
    };
    if (i >= data.size()) {
        *offset = i;
        return {};
    }
    if (data[i] == '\n') {
        i++;
        while (i < data.size() && std::isspace(data[i])) {
            i++;
        }
        std::string value;
        if (i < data.size() && (data[i] == '{' || data[i] == '[')) {
            read_value(i, value);
        }
        *offset = i;
        return { key, value };
    }
    for (; i < data.size() && (std::isspace(data[i]) || data[i] == ':'); i++);
    std::string value;
    read_value(i, value);
    *offset = i;
    return { key, value };
}
bool isNumber (std::string str) {
    int64_t value;
    auto result = std::from_chars(str.data(), str.data() + str.size(), value);
    return result.ec == std::errc{} && result.ptr == str.data() + str.size();
} 
bool isFloat (std::string str) {
    if (!str.contains('.') && !str.contains('e') && !str.contains('E')) {
        return false;
    }
    double value;
    auto result = std::from_chars(str.data(), str.data() + str.size(), value);
    return result.ec == std::errc{} && result.ptr == str.data() + str.size();
}
bool isBool (std::string str) {
    return str == "true" || str == "false";
}
bool isArray (std::string str) {
    return str.contains('[');
}
bool isJson (std::string str) {
    return str.contains('{');
}
std::span<uint8_t> getJsonSpan (
    std::span<uint8_t> data,
    size_t start,
    uint8_t opening_bracket,
    uint8_t closing_bracket
) {
    size_t opening = start;
    while (opening < data.size() && data[opening] != opening_bracket) {
        opening++;
    }
    if (opening == data.size()) {
        return {};
    }

    size_t depth = 0;
    bool quoted = false;
    bool escaped = false;
    for (size_t i = opening; i < data.size(); i++) {
        const uint8_t current = data[i];
        if (quoted) {
            if (escaped) {
                escaped = false;
            } else if (current == '\\') {
                escaped = true;
            } else if (current == '"') {
                quoted = false;
            }
            continue;
        }
        if (current == '"') {
            quoted = true;
        } else if (current == opening_bracket) {
            depth++;
        } else if (current == closing_bracket && --depth == 0) {
            return data.subspan(opening, i - opening + 1);
        }
    }
    return {};
}
enum class JSON_TYPE { STRING, ARRAY, JSON, INTEGER, DOUBLE, BOOL, NILL };

JSON_TYPE determineType (std::string str) {
    if (isArray(str)) {
        return JSON_TYPE::ARRAY;
    } else if (isJson(str)) {
        return JSON_TYPE::JSON;
    }
    else if (str.contains('\"')) {
        return JSON_TYPE::STRING;
    } else if (isNumber(str)) {
        return JSON_TYPE::INTEGER;
    } else if (isFloat(str)) {
        return JSON_TYPE::DOUBLE;
    } else if (isBool(str)) {
        return JSON_TYPE::BOOL;
    }
    return JSON_TYPE::NILL;
}

std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>, bool> simp::json::parseJsonBlock (std::string key, std::string value) {
    JSON_TYPE type = determineType(value);
    std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>, bool> out;
    switch (type) {
    case JSON_TYPE::STRING:
        out = value;    
    break;
    case JSON_TYPE::ARRAY:
    {
        /*auto array_data = getJsonSpan(data, line_start, '[', ']');
        if (!array_data.empty()) {
            std::vector<std::string> values;
            std::string temp;
            for (size_t i = 0 ; i < array_data.size(); i++) {
                if (array_data[i] == ',') {
                    values.push_back(temp);
                    temp = "";
                    continue;
                } else if (array_data[i] == '[' || array_data[i] == ']') {
                    continue;
                }
                temp.push_back(array_data[i]);
            }
            if (!temp.empty()) {
            values.push_back(temp);
            }
            for (auto& i : values) {

            }
        }*/
    }
    break;
    case JSON_TYPE::JSON:
    {
        /*auto json_data = getJsonSpan(data, line_start, '{', '}');
        if (!json_data.empty()) {
            simp::json nested;
            nested.parse(json_data);
            addMember(v.first, nested);
            offset = line_start + json_data.size() - 1;
        }*/
    }
    break;
    case JSON_TYPE::INTEGER:
        out = std::stol(value);
    break;
    case JSON_TYPE::DOUBLE:
        out = std::stod(value);
    break;
    case JSON_TYPE::BOOL:
        out = (value == "true") ? true : false;
    break;
    case JSON_TYPE::NILL:
        out = "";
      break;
    }
    return out;
}

bool simp::json::parse (std::span<uint8_t> data) {
    size_t offset = 0;
    while (offset < data.size()) {
        const size_t line_start = offset;
        auto v = readJsonLine(data, &offset);
        if (!v.second.empty() && v.second.back() == ',') {
            v.second.pop_back();
        }
        std::cout << v.first << " : " << v.second << "\n";
        if (v.first.empty()) {
            offset++;
            continue;
        }
        auto u = parseJsonBlock(v.first, v.second);
        json_map.insert(v.first, { u });
        offset++;
    }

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
std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>, bool> simp::json::getMember (std::string key){
    auto i = json_map.getValue(key);
    return i.value;
}