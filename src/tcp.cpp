#include "socket.hpp"
#include <sys/socket.h>
#include <sys/types.h>
#include <system_error>

simp::tcp_socket::tcp_socket (std::string addr, int port) : raw_socket(addr, port) {
    this->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->fd < 0) {
        throw std::system_error(errno, std::generic_category());
    }
}

simp::tcp_socket::~tcp_socket () {
    close();
}

simp::tcp_socket::tcp_socket (tcp_socket&& other) noexcept
    : raw_socket(other.fd, std::move(other.addr_string), other.addr_port) {
    this->addr = other.addr;
    other.fd = -1;
}

simp::tcp_socket& simp::tcp_socket::operator=(tcp_socket&& other) noexcept {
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

bool simp::tcp_socket::connect () {
    if (::connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        throw std::system_error(errno, std::generic_category());
        return false;
    }
    return true;
}

bool simp::tcp_socket::listen (int backlog) {
    int ret = ::listen(fd, backlog);
    if (ret == -1) {
        throw std::system_error(errno, std::generic_category());
    }
    return true;
}
simp::tcp_socket::tcp_socket(int fd, std::string addr_string, int addr_port) : raw_socket(fd, addr_string, addr_port) {

}

simp::tcp_socket simp::tcp_socket::accept () {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_fd = ::accept(fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        throw std::system_error(errno, std::generic_category());
    }

    char client_ip[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &client_addr.sin_addr,
                  client_ip, sizeof client_ip) == nullptr) {
        ::close(client_fd);
        throw std::system_error(errno, std::generic_category());
    }

    return tcp_socket(client_fd, client_ip, ntohs(client_addr.sin_port));
}

bool simp::tcp_socket::poll (int timeout) {
    return raw_socket::poll(timeout);
}

void simp::tcp_socket::close() {
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}
bool simp::tcp_socket::bind () {
    int ret = ::bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (ret == -1) {
        throw std::system_error(errno, std::generic_category());
    }
    return true;
}
long simp::tcp_socket::send (std::span<uint8_t> buf)  {
    long n = ::send(fd, buf.data(), buf.size(), 0);
    if (n < 0) {
        throw std::system_error(errno, std::generic_category());
    }
    return n;
}
long simp::tcp_socket::recv (std::span<uint8_t> buffer) {
    long n = ::recv(fd, buffer.data(), buffer.size(), 0);
    if (n < 0) {
        throw std::system_error(errno, std::generic_category());
    }

    return static_cast<int>(n);
}