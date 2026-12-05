#ifndef NMTSTATE_ENUMEVENT_HPP
#define NMTSTATE_ENUMEVENT_HPP
#include <cstdint>

enum class eNMTStateEnum : uint8_t
{
    kINITIALIZING = 0x00,
    kSTOPPED = 0x04,
    kOPERATIONAL = 0x05,
    kPRE_OPERATIONAL = 0x7F,
    kUNKNOWN = 0x99,

};

constexpr uint8_t getNMTStateAsInteger(eNMTStateEnum state) {
    return static_cast<uint8_t>(state);
}

#endif // NMTSTATE_ENUMEVENT_HPP