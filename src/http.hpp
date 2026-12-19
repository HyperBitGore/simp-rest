#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace simp {
    enum class RESPONSE { OK = 200, BAD = 400, INTERNAL_ERROR = 500 };
    class http {
        private:
        std::vector<uint8_t> buffer;
        // TODO switch this to an ordered map
        std::vector<std::pair<std::string, std::string>> header;
        public:
        http ();
        ~http();
        http (const http& h);
        http (http&& h);
        http& operator=(const http& h);
        http& operator=(http&& h);
        void addheaderpart (std::string key, std::string value);
        void setbuffer (std::vector<uint8_t> b);
        std::vector<uint8_t>& getbuffer ();
        virtual RESPONSE send ();
        virtual RESPONSE recv ();
    };
}