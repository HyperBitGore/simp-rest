#pragma once
#include "ordered_map.hpp"
#include "socket.hpp"
#include "json.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace simp {
    enum class HTTP_MODE { HTTP1_1, HTTP2, HTTP3};
    enum class RESPONSE { OK = 200, BAD = 400, INTERNAL_ERROR = 500 };
    enum class MODE { GET, PUT, POST };
    class http {
        private:
        std::vector<uint8_t> body;
        ordered_map<std::string, std::string> header;
        tcp_socket socket;
        std::string host;
        std::string path;
        int port;
        bool connected = false;
        http (const std::string& address, int port, tcp_socket& listener);
        RESPONSE send_message (std::string head);
        public:
        http (std::string address, int port);
        ~http();
        http (const http& h) = delete;
        http& operator=(const http& h) = delete;
        http (http&& h) noexcept = default;
        http& operator=(http&& h) noexcept = default;
        std::string getHost () {
            return host;
        }
        std::string getPath () {
            return path;
        }
        void addheaderpart (std::string key, std::string value);
        void setbody (std::vector<uint8_t> b);
        std::vector<uint8_t>& getbody ();
        void close ();
        bool listen ();
        bool poll (int timeout);
        http accept ();
        RESPONSE send (RESPONSE status);
        virtual RESPONSE send (MODE mode, std::string path);
        virtual json recv ();
    };
}