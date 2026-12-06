#ifndef UNIQUE_FD_HPP
#define UNIQUE_FD_HPP

// Owns a POSIX file descriptor and closes it on destruction (RAII).
//
// Ownership is unique, as with std::unique_ptr: a UniqueFd cannot be copied (two owners would
// close the same descriptor twice), only moved, which transfers the ownership and leaves the
// source invalid (-1).
class UniqueFd {
public:
    UniqueFd() noexcept = default;
    explicit UniqueFd(int fd) noexcept;

    ~UniqueFd();

    UniqueFd(const UniqueFd &) = delete;
    UniqueFd &operator=(const UniqueFd &) = delete;

    // noexcept: lets standard containers move (rather than copy) UniqueFd on reallocation
    UniqueFd(UniqueFd &&other) noexcept;
    UniqueFd &operator=(UniqueFd &&other) noexcept;

    int Get() const noexcept;
    bool IsValid() const noexcept;
    explicit operator bool() const noexcept;

    // Gives the descriptor up without closing it: the caller becomes responsible for it
    int Release() noexcept;

    // Closes the current descriptor, if any, and takes ownership of fd
    void Reset(int fd = -1) noexcept;

private:
    int fd_ = -1;
};

#endif  // UNIQUE_FD_HPP
