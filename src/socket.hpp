#pragma once
#include <netinet/in.h>
#include <span>
#ifdef __linux__
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#endif
#include <string>
#include <system_error>

// destructor automatically closes them
// base socket class isn't constructable, use derived classes instead
namespace simp {
    enum class SOCKET_OPTIONS {
        DEBUG = SO_DEBUG,
        REUSE_ADDR = SO_REUSEADDR,
        TYPE = SO_TYPE,
        ERROR = SO_ERROR,
        DONTROUTE = SO_DONTROUTE,
        BROADCAST = SO_BROADCAST,
        SND_BUF = SO_SNDBUF,
        RCV_BUF = SO_RCVBUF,
        KEEPALIVE = SO_KEEPALIVE,
        OOBINLINE = SO_OOBINLINE,
        REUSE_PORT = SO_REUSEPORT,
        RCVLOWAT = SO_RCVLOWAT,
        SNDLOWAT = SO_SNDLOWAT,
        RCVTIMEO = SO_RCVTIMEO,
        SNDTIMEO = SO_SNDTIMEO,
        ACCEPTCONN = SO_ACCEPTCONN,
        LINGER = SO_LINGER
    };
    class raw_socket {
        protected:
        #ifdef __linux__
        int32_t fd;
        struct sockaddr_in addr;
        #endif
        std::string addr_string;
        int addr_port;
        raw_socket (std::string addr_string, int port) {
            this->addr_string = addr_string;
            this->addr_port = port;
            #ifdef __linux__
            addrinfo hints{};
            hints.ai_family = AF_INET;

            addrinfo* result = nullptr;
            const int error = getaddrinfo(
                addr_string.c_str(),
                nullptr,
                &hints,
                &result
            );

            if (error != 0) {
                throw std::runtime_error(gai_strerror(error));
            }

            addr = *reinterpret_cast<sockaddr_in*>(result->ai_addr);
            addr.sin_port = htons(port);

            freeaddrinfo(result);
            #endif
        }
        raw_socket (int fd, std::string addr_string, int addr_port) {
            this->addr_string = addr_string;
            this->fd = fd;
            this->addr_port = addr_port;
        }
        ~raw_socket () = default;
        public:
        raw_socket () = delete;
        bool set_option (SOCKET_OPTIONS option, const void *value, socklen_t length) {
            if (setsockopt(fd, SOL_SOCKET, static_cast<int>(option), value, length) < 0) {
                throw std::system_error(errno, std::generic_category());
            }
            return true;
        }
        bool set_option (SOCKET_OPTIONS option, int value) {
            return set_option(option, &value, sizeof(value));
        }
        bool set_option (SOCKET_OPTIONS option, const struct linger &value) {
            return set_option(option, &value, sizeof(value));
        }
        bool get_option (SOCKET_OPTIONS option, void *value, socklen_t *length) {
            if (getsockopt(fd, SOL_SOCKET, static_cast<int>(option), value, length) < 0) {
                throw std::system_error(errno, std::generic_category());
            }
            return true;
        }
        bool get_option (SOCKET_OPTIONS option, int &value) {
            socklen_t length = sizeof(value);
            return get_option(option, &value, &length);
        }
        bool get_option (SOCKET_OPTIONS option, struct linger &value) {
            socklen_t length = sizeof(value);
            return get_option(option, &value, &length);
        }
        virtual void close() = 0;
        virtual bool bind () = 0;
        virtual long send (std::span<uint8_t> buf) = 0;
        virtual long recv (std::span<uint8_t> buffer) = 0;
        virtual bool poll (int timeout) {
            pollfd pfd{
                .fd = fd,
                .events = POLLIN,
                .revents = 0
            };
            int ret = ::poll(&pfd, 1, timeout);
            return ret > 0 && (pfd.revents & POLLIN);
        }
    };
    class tcp_socket : public raw_socket {
        private:
        tcp_socket(int fd, std::string addr_string, int addr_port);
        public:
        tcp_socket (std::string addr, int port);
        ~tcp_socket ();
        tcp_socket (const tcp_socket&) = delete;
        tcp_socket& operator=(const tcp_socket&) = delete;
        tcp_socket (tcp_socket&& other) noexcept;
        tcp_socket& operator=(tcp_socket&& other) noexcept;
        bool connect ();
        bool listen (int backlog);
        tcp_socket accept ();
        void close() override;
        bool bind () override;
        long send (std::span<uint8_t> buf) override;
        long recv (std::span<uint8_t> buffer) override;
        bool poll (int timeout) override;
    };
    class udp_socket : public raw_socket {
        private:
        public:
        udp_socket (std::string addr, int port);
        ~udp_socket ();
        udp_socket (const udp_socket&) = delete;
        udp_socket& operator=(const udp_socket&) = delete;
        udp_socket (udp_socket&& other) noexcept;
        udp_socket& operator=(udp_socket&& other) noexcept;
        void close() override;
        bool bind () override;
        long send (std::span<uint8_t> buf) override;
        long recv (std::span<uint8_t> buffer) override;
        bool poll (int timeout) override;
    };
}