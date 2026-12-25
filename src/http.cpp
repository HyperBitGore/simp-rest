#include "http.hpp"

simp::http::http (std::string address, int port)
    : socket(address, port), host(std::move(address)), port(port) {}

simp::http::~http() = default;
void simp::http::addheaderpart (std::string key, std::string value) {
    this->header.push_back({ key, value });
}
void simp::http::setbody (std::vector<uint8_t> b) {
    this->body = std::move(b);
}
std::vector<uint8_t>& simp::http::getbody () {
    return this->body;
}

void simp::http::close () {
    socket.close();
}

simp::RESPONSE simp::http::send (MODE mode) {
    if (!connected) {
        socket.connect();
        connected = true;
    }

    std::vector<uint8_t> out;
    const char* method;
    switch (mode) {
    case MODE::GET:
        method = "GET";
        break;
    case MODE::PUT:
        method = "PUT";
        break;
    case MODE::POST:
        method = "POST";
        break;
    }

    const std::string request_line =
        std::string(method) + " / HTTP/1.1\r\n";
    out.insert(out.end(), request_line.begin(), request_line.end());

    const std::string host_header =
        "Host: " + host + (port == 80 ? "" : ":" + std::to_string(port)) + "\r\n";
    out.insert(out.end(), host_header.begin(), host_header.end());

    for (auto& i : header) {
        out.insert(out.end(), i.first.begin(), i.first.end());
        out.insert(out.end(), {':', ' '});
        out.insert(out.end(), i.second.begin(), i.second.end());
        out.insert(out.end(), {'\r', '\n'});
    }

    const std::string length_header =
        "Content-Length: " + std::to_string(body.size()) + "\r\n";
    out.insert(out.end(), length_header.begin(), length_header.end());
    out.insert(out.end(), {'\r', '\n'});
    out.insert(out.end(), body.begin(), body.end());

    std::span<uint8_t> remaining(out);
    while (!remaining.empty()) {
        const long written = socket.send(remaining);
        if (written <= 0) {
            throw std::system_error(EPIPE, std::generic_category());
        }
        remaining = remaining.subspan(static_cast<std::size_t>(written));
    }

    return RESPONSE::OK;
}
simp::json simp::http::recv () {
    std::vector<uint8_t> output;
    std::array<uint8_t, 1024 * 1024> recv_buffer;
    long n = (n = socket.recv(recv_buffer));
    while (n > 0) {
        for (long i = 0; i < n; i++) {
            output.push_back(recv_buffer[i]);
        }
        if (n < recv_buffer.size() - 1) {
            n = 0;
        }
        n = (n = socket.recv(recv_buffer));
    }
    // process somehow??
    json json;
    json.parse(output);
    return json;
}