#ifndef UNIQUE_FD_HPP
#define UNIQUE_FD_HPP

#include <unistd.h>
#include <utility>

// Owns a POSIX file descriptor and closes it on destruction (RAII).
//
// Ownership is unique, as with std::unique_ptr: a UniqueFd cannot be copied (two owners would
// close the same descriptor twice), only moved, which transfers the ownership and leaves the
// source invalid (-1).
class UniqueFd {
public:
    UniqueFd() noexcept = default;
    explicit UniqueFd(int fd) noexcept : fd_(fd) {}

    ~UniqueFd() { reset(); }

    UniqueFd(const UniqueFd &) = delete;
    UniqueFd &operator=(const UniqueFd &) = delete;

    // noexcept: lets standard containers move (rather than copy) UniqueFd on reallocation
    UniqueFd(UniqueFd &&other) noexcept : fd_(other.release()) {}
    UniqueFd &operator=(UniqueFd &&other) noexcept {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    int get() const noexcept { return fd_; }
    bool valid() const noexcept { return fd_ >= 0; }
    explicit operator bool() const noexcept { return valid(); }

    // Gives the descriptor up without closing it: the caller becomes responsible for it
    int release() noexcept { return std::exchange(fd_, -1); }

    // Closes the current descriptor, if any, and takes ownership of fd
    void reset(int fd = -1) noexcept {
        if (fd_ >= 0) {
            ::close(fd_);
        }
        fd_ = fd;
    }

private:
    int fd_ = -1;
};

#endif  // UNIQUE_FD_HPP
