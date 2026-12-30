#pragma once
#include "http.hpp"
#include "json.hpp"
#include <functional>
#include <string>
#include <thread>
// TODO
//  - https
//  - https tests
//  - basic https server
//  - https server tests
//  - file serving
//  - file serving tests
//  - example web server

namespace simp {
    enum class HTTP_MODE { HTTP1_1, HTTP2, HTTP3};
    // make it kind've like how go's http handlers work
    class http_server {
        private:
        using http_handler = std::function<void(http req, json json)>;
        std::unordered_map<std::string, http_handler> handler_map;
        bool https;
        HTTP_MODE mode;
        std::atomic<bool> q = false;
        public:
        http_server (HTTP_MODE http_mode = HTTP_MODE::HTTP1_1, bool https = true);
        void addHttpHandler (std::string path, http_handler handler);
        void removeHttpHandler (std::string path);
        bool listen (int port);
        void quit ();
    };

}