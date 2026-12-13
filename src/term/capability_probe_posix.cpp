// capability_probe_posix.cpp —— 侧探的真实 I/O（POSIX tty）
#include "termchart/term/capability_probe.hpp"

#if !defined(_WIN32)
#include <poll.h>
#include <unistd.h>

#include <cerrno>

namespace termchart::term {
namespace {

std::size_t tty_write(void* /*ctx*/, const char* data, std::size_t size) {
    std::size_t written = 0;
    while (written < size) {
        const ssize_t n = ::write(STDOUT_FILENO, data + written, size - written);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            break;
        }
        written += static_cast<std::size_t>(n);
    }
    return written;
}

std::size_t tty_read(void* /*ctx*/, char* buffer, std::size_t capacity, int timeout_ms) {
    pollfd pfd{};
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    const int ready = ::poll(&pfd, 1, timeout_ms > 0 ? timeout_ms : 0);
    if (ready <= 0) {
        return 0;  // 超时或出错：交给调用方的空转计数处理
    }
    const ssize_t n = ::read(STDIN_FILENO, buffer, capacity);
    if (n <= 0) {
        return 0;
    }
    return static_cast<std::size_t>(n);
}

}  // namespace

ProbeIo make_stdio_probe_io() {
    if (::isatty(STDIN_FILENO) == 0 || ::isatty(STDOUT_FILENO) == 0) {
        return ProbeIo{};
    }
    return ProbeIo{nullptr, &tty_write, &tty_read};
}

}  // namespace termchart::term

#endif  // !defined(_WIN32)
