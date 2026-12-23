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
        using json_array = std::vector<std::shared_ptr<json_value>>;
        struct json_value {
            std::variant<std::string, int64_t, double, std::shared_ptr<json>, json_array, bool> value;
        };
        ordered_map<std::string, json_value> json_map;
        std::variant<std::string, int64_t, double, std::shared_ptr<simp::json>, std::vector<std::shared_ptr<simp::json::json_value>>, bool> parseJsonBlock (std::string key, std::string value);
        public:
        std::span<uint8_t> serialize ();
        bool parse (std::span<uint8_t> data);
        void addMember (std::string key, std::string value);
        void addMember (std::string key, int64_t value);
        void addMember (std::string key, double value);
        void addMember (std::string key, json value);
        void addMember (std::string key, bool value);
        std::variant<std::string, int64_t, double, std::shared_ptr<json>, json_array, bool> getMember (std::string key);
    };
}