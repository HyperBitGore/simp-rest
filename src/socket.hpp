#pragma once
#include <netinet/in.h>
#include <span>
#ifdef __linux__
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
#endif
#include <string>

// destructor automatically closes them
// base socket class isn't constructable, use derived classes instead
namespace simp {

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
            addr = {
                .sin_family = AF_INET,
                .sin_port = htons(port)
            };
            inet_pton(AF_INET, addr_string.c_str(), &addr.sin_addr);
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
        virtual void close() = 0;
        virtual bool bind () = 0;
        virtual long send (std::span<uint8_t> buf) = 0;
        virtual long recv (std::span<uint8_t> buffer) = 0;
    };
    class tcp_socket : public raw_socket {
        private:
        tcp_socket(int fd, std::string addr_string, int addr_port);
        public:
        tcp_socket (std::string addr, int port);
        ~tcp_socket ();
        bool connect ();
        bool listen (int backlog);
        tcp_socket accept ();
        void close() override;
        bool bind () override;
        long send (std::span<uint8_t> buf) override;
        long recv (std::span<uint8_t> buffer) override;
    };
    class udp_socket : public raw_socket {
        private:
        public:
        udp_socket (std::string addr, int port);
        ~udp_socket ();
        void close() override;
        bool bind () override;
        long send (std::span<uint8_t> buf) override;
        long recv (std::span<uint8_t> buffer) override;
    };
}