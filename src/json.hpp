#pragma once

#include "ordered_map.hpp"
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <variant>
namespace simp {
    class json {
        private:
        struct json_value;
        using json_array = std::vector<json_value>;
        struct json_value {
            std::variant<std::string, int64_t, double, std::shared_ptr<json>, json_array, bool> value;
        };
        struct json_temp;
        using json_temp_array = std::vector<json_temp>; 
        struct json_temp {
            std::string key;
            using j_value = std::variant<std::string, int64_t, double, json_temp_array, bool>;
            std::variant<j_value, std::vector<j_value>> value;
        };
        std::vector<json_temp> parseJson (std::span<uint8_t> data);
        ordered_map<std::string, json_value> json_map;
        std::string serialized;
        void writeObject (std::string& out, size_t depth);
        static void writeValue (std::string& out, const json_value& value, size_t depth);
        std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>, bool> parseJsonBlock (std::string key, std::string value);
        public:
        // Borrows this object's buffer until the next serialize() or object invalidation.
        std::span<uint8_t> serialize ();
        bool parse (std::span<uint8_t> data);
        decltype(json_value::value)& operator[] (const std::string& key) {
            return json_map[key].value;
        }
        void addMember (std::string key, std::string value);
        void addMember (std::string key, int64_t value);
        void addMember (std::string key, double value);
        void addMember (std::string key, json value);
        void addMember (std::string key, bool value);
        std::variant<std::string, int64_t, double, std::shared_ptr<json>, json_array, bool> getMember (std::string key);
    };
}