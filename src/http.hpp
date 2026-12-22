#pragma once
#include "socket.hpp"
#include "json.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace simp {
    enum class RESPONSE { OK = 200, BAD = 400, INTERNAL_ERROR = 500 };
    enum class MODE { GET, PUT, POST };
    class http {
        private:
        std::vector<uint8_t> body;
        // TODO switch this to an ordered map
        std::vector<std::pair<std::string, std::string>> header;
        tcp_socket socket;
        std::string host;
        int port;
        bool connected = false;
        public:
        http (std::string address, int port);
        ~http();
        http (const http& h) = delete;
        http& operator=(const http& h) = delete;
        http (http&& h) noexcept = default;
        http& operator=(http&& h) noexcept = default;
        void addheaderpart (std::string key, std::string value);
        void setbody (std::vector<uint8_t> b);
        std::vector<uint8_t>& getbody ();
        void close ();
        virtual RESPONSE send (MODE mode);
        virtual RESPONSE recv ();
    };
}