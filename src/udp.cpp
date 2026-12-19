#include "socket.hpp"
#include <system_error>


simp::udp_socket::udp_socket (std::string addr, int port) : raw_socket(addr, port) {
    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
}

simp::udp_socket::~udp_socket () {
    close();
}

void simp::udp_socket::close() {
    ::close(fd);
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