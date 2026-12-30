#include "simp-rest.hpp"
#include "http.hpp"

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
    if (q.load()) {
        return false;
    }
    http listener("127.0.0.1", port);
    if (!listener.listen()) {
        return false;
    }
    http req_http = listener.accept();
    json req = req_http.recv();
    std::string target = req_http.getPath();
    auto it = this->handler_map.find(target);
    if (it == handler_map.end()) {
        return false;
    }
    it->second(std::move(req_http), req);
    return true;
}

void simp::http_server::quit () {
    this->q.store(true);
}