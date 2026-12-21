#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>

#ifdef WITH_SYSTEMD
#include <systemd/sd-daemon.h>
#endif

namespace {

std::atomic<bool> g_running{true};

void handle_signal(int) {
    g_running.store(false);
}

struct Config {
    std::string group = "239.255.0.1";
    std::uint16_t port = 5000;
};

bool parse_args(int argc, char* argv[], Config& cfg) {
    for (int i = 1; i < argc; ++i) {
        std::string_view arg{argv[i]};
        if (arg == "--group" && i + 1 < argc) {
            cfg.group = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            int p = std::stoi(argv[++i]);
            if (p <= 0 || p > 65535) {
                std::cerr << "Invalid port: " << p << '\n';
                return false;
            }
            cfg.port = static_cast<std::uint16_t>(p);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: udp-listener [--group IP] [--port PORT]\n";
            return false;
        } else {
            std::cerr << "Unknown argument: " << arg << '\n';
            return false;
        }
    }
    return true;
}

std::string sanitize_payload(const char* data, std::size_t len) {
    std::string out;
    out.reserve(len);
    for (std::size_t i = 0; i < len; ++i) {
        unsigned char c = static_cast<unsigned char>(data[i]);
        out.push_back(std::isprint(c) ? static_cast<char>(c) : '.');
    }
    return out;
}

}  // namespace

int main(int argc, char* argv[]) {
    Config cfg;
    if (!parse_args(argc, argv, cfg)) {
        return 1;
    }

    struct sigaction sa{};
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::cerr << "socket() failed: " << std::strerror(errno) << '\n';
        return 1;
    }

    int reuse = 1;
    if (::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        std::cerr << "setsockopt(SO_REUSEADDR) failed: " << std::strerror(errno) << '\n';
        ::close(fd);
        return 1;
    }

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(cfg.port);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&local), sizeof(local)) < 0) {
        std::cerr << "bind() failed: " << std::strerror(errno) << '\n';
        ::close(fd);
        return 1;
    }

    ip_mreq mreq{};
    if (::inet_pton(AF_INET, cfg.group.c_str(), &mreq.imr_multiaddr) != 1) {
        std::cerr << "Invalid multicast group: " << cfg.group << '\n';
        ::close(fd);
        return 1;
    }
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    // Binding the port does not join the multicast group.
    if (::setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        std::cerr << "setsockopt(IP_ADD_MEMBERSHIP) failed: " << std::strerror(errno) << '\n';
        ::close(fd);
        return 1;
    }

    std::cout << "udp-listener: listening on " << cfg.group << ':' << cfg.port << std::endl;

#ifdef WITH_SYSTEMD
    sd_notify(0, "READY=1");
#endif

    std::array<char, 2048> buf{};
    while (g_running.load()) {
        sockaddr_in sender{};
        socklen_t sender_len = sizeof(sender);
        ssize_t n = ::recvfrom(
            fd, buf.data(), buf.size(), 0,
            reinterpret_cast<sockaddr*>(&sender), &sender_len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "recvfrom() failed: " << std::strerror(errno) << '\n';
            break;
        }

        char addr_str[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &sender.sin_addr, addr_str, sizeof(addr_str));
        std::cout << "from=" << addr_str << ':' << ntohs(sender.sin_port)
                  << " bytes=" << n
                  << " payload=\"" << sanitize_payload(buf.data(), static_cast<std::size_t>(n))
                  << '\"' << std::endl;
    }

    ::setsockopt(fd, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq, sizeof(mreq));
    ::close(fd);
    std::cout << "udp-listener: stopped" << std::endl;
    return 0;
}
