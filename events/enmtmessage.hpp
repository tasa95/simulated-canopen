#ifndef NMTMESSAGE_ENUM_HPP
#define NMTMESSAGE_ENUM_HPP
#include <cstdint>

enum class eNMTMessage : uint8_t {
  kNMT_OP = 1,
  kNMT_STOP = 2,
  kNMT_PREOP = 128,
  kNMT_RESET_APP = 129,
  kNMT_RESET_COMM = 130,
};

constexpr uint8_t getNMTMessageAsInteger(eNMTMessage message) {
    return static_cast<uint8_t>(message);
}

#endif // NMTMESSAGE_ENUM_HPP