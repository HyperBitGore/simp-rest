#include "http.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <optional>
#include <string_view>
#include <strings.h>

simp::http::http (std::string address, int port)
    : socket(address, port), host(std::move(address)), port(port) {}

simp::http::~http() = default;
simp::http::http (const std::string& address, int port, tcp_socket& listener)
    : socket(listener.accept()), host(address), port(port), connected(true) {}

simp::http simp::http::accept () {
    return http(host, port, socket);
}
bool simp::http::poll (int timeout) {
    return socket.poll(timeout);
}

void simp::http::addheaderpart (std::string key, std::string value) {
    this->header.insert(key, value);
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

bool simp::http::listen () {
    bool binded = socket.bind();
    if (!binded) {
        return false;
    }
    return socket.listen(10);
}

simp::RESPONSE simp::http::send (MODE mode, std::string path) {
    if (!connected) {
        socket.connect();
        connected = true;
    }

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
        std::string(method) + " " + path + " HTTP/1.1\r\n";
    const std::string host_header =
        "Host: " + host + (port == 80 ? "" : ":" + std::to_string(port)) + "\r\n";
    return send_message(request_line + host_header);
}

simp::RESPONSE simp::http::send (RESPONSE status) {
    return send_message("HTTP/1.1 " + std::to_string(static_cast<int>(status)) + " \r\n");
}

simp::RESPONSE simp::http::send_message (std::string head) {
    std::vector<uint8_t> out(head.begin(), head.end());
    for (auto& i : header.getOrderedValues()) {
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
    std::string head;
    uint8_t byte;
    while (!head.ends_with("\r\n\r\n")) {
        if (head.size() >= 65536 || socket.recv({&byte, 1}) == 0)
            throw std::runtime_error("Invalid HTTP header");
        head.push_back(static_cast<char>(byte));
    }

    std::optional<size_t> length;
    size_t start = head.find("\r\n") + 2;
    while (head[start] != '\r') {
        const size_t end = head.find("\r\n", start);
        std::string_view line(head.data() + start, end - start);
        if (line.size() >= 15 && strncasecmp(line.data(), "Content-Length:", 15) == 0) {
            line.remove_prefix(15);
            const auto first = line.find_first_not_of(" \t");
            if (length || first == line.npos) throw std::runtime_error("Invalid Content-Length");
            line = line.substr(first, line.find_last_not_of(" \t") - first + 1);
            size_t value;
            auto [ptr, ec] = std::from_chars(line.data(), line.data() + line.size(), value);
            if (ec != std::errc{} || ptr != line.data() + line.size())
                throw std::runtime_error("Invalid Content-Length");
            length = value;
        }
        start = end + 2;
    }
    if (!length && !head.starts_with("HTTP/")) length = 0;
    auto begin = head.find("/");
    std::string path;
    if (begin == std::string::npos) {
        length = 0;
    } else {
        auto i = begin;
        for (; i < head.size() && !std::isspace(head[i]); i++) {
            path.push_back(head[i]);
        }
    }
    this->path = path;
    std::vector<uint8_t> output;
    std::array<uint8_t, 4096> buffer;
    while (!length || output.size() < *length) {
        const size_t count = length ? std::min(buffer.size(), *length - output.size()) : buffer.size();
        const long n = socket.recv(std::span(buffer).first(count));
        if (!n) {
            if (length) throw std::runtime_error("Incomplete HTTP body");
            break;
        }
        output.insert(output.end(), buffer.begin(), buffer.begin() + n);
    }
    json json;
    json.parse(output);
    return json;
}