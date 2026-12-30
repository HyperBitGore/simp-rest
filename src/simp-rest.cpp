#include "simp-rest.hpp"
#include "http.hpp"
#include <iostream>

simp::http_server::http_server (simp::HTTP_MODE http_mode, bool https) {
    this->mode = http_mode;
    this->https = https;
}
void simp::http_server::addHttpHandler (std::string path, http_handler handler) {
    this->handler_map.insert({path, handler});
}
void simp::http_server::removeHttpHandler (std::string path) {
    this->handler_map.erase(path);
}

bool simp::http_server::listen (int port) {
    http listener("127.0.0.1", port);
    if (!listener.listen()) {
        return false;
    }
    http req_http = listener.accept();
    json req = req_http.recv();
    std::string target = req_http.getPath();
    return true;
}