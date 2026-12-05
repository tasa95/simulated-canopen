#ifndef ISIMULATED_CAN_OPEN_EVENT_HPP
#define ISIMULATED_CAN_OPEN_EVENT_HPP
#include <cstdint>

class ISimulatedCanOpenEvent {
   public:
    virtual ~ISimulatedCanOpenEvent() = default;
    virtual uint8_t getType() = 0;
};
#endif  // ISIMULATED_CAN_OPEN_EVENT_HPP
