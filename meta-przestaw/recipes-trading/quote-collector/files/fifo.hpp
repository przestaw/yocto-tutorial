#pragma once
#include <cerrno>
#include <climits>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

struct FifoSink {
    std::string path;
    unsigned long forwarded = 0, dropped = 0;

    void write_line(std::string line) {
        bool sent = false;
        // Include the newline in the atomic write limit.
        if (line.size() < PIPE_BUF && line.find_first_of("\r\n") == std::string::npos) {
            line += '\n';
            int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
            if (fd >= 0) {
                struct stat st{};
                if (::fstat(fd, &st) == 0 && S_ISFIFO(st.st_mode)) {
                    auto n = ::write(fd, line.data(), line.size());
                    sent = n == static_cast<ssize_t>(line.size());
                    if (n < 0 && errno != EAGAIN && errno != EPIPE) std::perror("write");
                } else {
                    std::cerr << "expected FIFO: " << path << '\n';
                }
                ::close(fd);
            } else if (errno != ENXIO) {
                std::perror(path.c_str());
            }
        }
        if (sent) ++forwarded;
        else ++dropped;
        std::cout << "forwarded=" << forwarded << " dropped=" << dropped << std::endl;
    }
};
