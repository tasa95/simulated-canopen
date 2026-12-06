#ifndef NMTMESSAGE_ENUM_HPP
#define NMTMESSAGE_ENUM_HPP
#include <cstdint>

enum class NmtMessage : uint8_t {
  kOperational = 1,
  kStop = 2,
  kPreOperational = 128,
  kResetApp = 129,
  kResetComm = 130,
};

constexpr uint8_t getNMTMessageAsInteger(NmtMessage message) {
    return static_cast<uint8_t>(message);
}

#endif // NMTMESSAGE_ENUM_HPP