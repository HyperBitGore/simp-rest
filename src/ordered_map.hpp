#pragma once

#include <unordered_map>
#include <vector>
namespace simp {

    // maintains list by insertion order
    // switch to vector and map contains indexs?
    template <typename Key, typename T>
    class ordered_map {
        private:
        struct unit {
            T value;
            Key next;
        };
        Key first{};
        Key last{};
        std::unordered_map<Key, unit> map;
        public:
        ordered_map<Key, T>() = default;
        bool insert (Key key, T value) {
            auto [f1, inserted] = map.insert({key, {value, Key()}});
            if (!inserted) {
                return false;
            }
            if (map.size() == 1) {
                first = key;
            }
            auto it = map.find(last);
            if (it != map.end()) {
                it->second.next = key;
            }
            last = key;
            return true;
        }
        T& operator[] (const Key& key) {
            auto it = map.find(key);
            if (it != map.end()) {
                return it->second.value;
            }
            insert(key, T{});
            return map.at(key).value;
        }
        T getValue (Key key) {
            auto it = map.find(key);
            if (it != map.end()) {
                return it->second.value;
            }
            return T();
        }
        bool setKeyValue (Key key, T value) {
            auto it = map.find(key);
            if (it == map.end()) {
                return false;
            }
            it->second.value = value;
            return true;
        }
        std::vector<std::pair<Key, T>> getOrderedValues () {
            std::vector<std::pair<Key, T>> out;
            Key current = first;
            while (out.size() < map.size()) {
                auto it = map.find(current);
                if (it == map.end()) {
                    break;
                }    
                out.push_back({it->first, it->second.value});
                current = it->second.next;
            }
            return out;
        }
    };
}