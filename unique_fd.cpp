#include "unique_fd.hpp"

#include <unistd.h>
#include <utility>

UniqueFd::UniqueFd(int fd) noexcept : fd_(fd) {}

UniqueFd::~UniqueFd() {
    Reset();
}

UniqueFd::UniqueFd(UniqueFd &&other) noexcept : fd_(other.Release()) {}

UniqueFd &UniqueFd::operator=(UniqueFd &&other) noexcept {
    if (this != &other) {
        Reset(other.Release());
    }
    return *this;
}

int UniqueFd::Get() const noexcept {
    return fd_;
}

bool UniqueFd::IsValid() const noexcept {
    return fd_ >= 0;
}

UniqueFd::operator bool() const noexcept {
    return IsValid();
}

int UniqueFd::Release() noexcept {
    return std::exchange(fd_, -1);
}

void UniqueFd::Reset(int fd) noexcept {
    if (fd_ >= 0) {
        ::close(fd_);
    }
    fd_ = fd;
}
