#ifndef SHORTHAND_OPERATIONS_ADAPTER_UTILS_H
#define SHORTHAND_OPERATIONS_ADAPTER_UTILS_H

#include <cerrno>
#include <cstdlib>

#ifndef _WIN32
#include <cstddef>
#include <string>
#include <sys/socket.h>
#include <sys/time.h>
#endif

namespace shorthand::operations {

inline bool parseUnsigned(const char *text, unsigned long maximum, unsigned long &value) {
    if (text == nullptr || *text == '\0' || *text == '-')
        return false;
    errno = 0;
    char *end = nullptr;
    const unsigned long parsed = std::strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed > maximum)
        return false;
    value = parsed;
    return true;
}

#ifndef _WIN32

inline bool sendAll(int fd, const std::string &data) {
    std::size_t offset = 0;
    while (offset < data.size()) {
#ifdef MSG_NOSIGNAL
        const ssize_t sent = ::send(fd, data.data() + offset, data.size() - offset, MSG_NOSIGNAL);
#else
        const ssize_t sent = ::send(fd, data.data() + offset, data.size() - offset, 0);
#endif
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            return false;
        offset += static_cast<std::size_t>(sent);
    }
    return true;
}

inline void setSocketTimeouts(int fd, unsigned timeout_ms) {
    timeval timeout{};
    timeout.tv_sec = static_cast<time_t>(timeout_ms / 1000);
    timeout.tv_usec = static_cast<suseconds_t>((timeout_ms % 1000) * 1000);
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
}

#endif

} // namespace shorthand::operations

#endif // SHORTHAND_OPERATIONS_ADAPTER_UTILS_H
