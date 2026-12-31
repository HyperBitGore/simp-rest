#include "socket.hpp"
#include <system_error>


simp::udp_socket::udp_socket (std::string addr, int port) : raw_socket(addr, port) {
    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        throw std::system_error(errno, std::generic_category());
    }
}

simp::udp_socket::~udp_socket () {
    close();
}

simp::udp_socket::udp_socket (udp_socket&& other) noexcept
    : raw_socket(other.fd, std::move(other.addr_string), other.addr_port) {
    this->addr = other.addr;
    other.fd = -1;
}

simp::udp_socket& simp::udp_socket::operator=(udp_socket&& other) noexcept {
    if (this != &other) {
        close();
        this->fd = other.fd;
        this->addr = other.addr;
        this->addr_string = std::move(other.addr_string);
        this->addr_port = other.addr_port;
        other.fd = -1;
    }
    return *this;
}

bool simp::udp_socket::poll (int timeout) {
    return raw_socket::poll(timeout);
}

void simp::udp_socket::close() {
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}
bool simp::udp_socket::bind () {
    int ret = ::bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (ret == -1) {
        throw std::system_error(errno, std::generic_category());
    }
    return true;
}
long simp::udp_socket::send (std::span<uint8_t> buf) {
    long n = sendto(fd, buf.data(), buf.size(), 0, (struct sockaddr*)&addr, sizeof(addr));
    if (n == -1) {
        throw std::system_error(errno, std::generic_category());
    }
    return n;
}
long simp::udp_socket::recv (std::span<uint8_t> buffer) {
    socklen_t addr_len = sizeof(addr);
    long n = recvfrom(fd, buffer.data(), buffer.size(), 0, (struct sockaddr*)&addr, &addr_len);
    if (n == -1) {
        throw std::system_error(errno, std::generic_category());
    }
    return n;
}