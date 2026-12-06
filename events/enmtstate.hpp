#ifndef NMTSTATE_ENUMEVENT_HPP
#define NMTSTATE_ENUMEVENT_HPP
#include <cstdint>

enum class NmtState : uint8_t
{
    kInitializing = 0x00,
    kStopped = 0x04,
    kOperational = 0x05,
    kPreOperational = 0x7F,
    kUnknown = 0x99,

};

constexpr uint8_t getNMTStateAsInteger(NmtState state) {
    return static_cast<uint8_t>(state);
}

#endif // NMTSTATE_ENUMEVENT_HPP