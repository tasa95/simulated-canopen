#ifndef ERRORFRAME_RECEIVEDEVENT_HPP
#define ERRORFRAME_RECEIVEDEVENT_HPP
#include "isimulated_canopen_event.hpp"
#include <cstdint>


class ErrorFrameReceivedEvent : public ISimulatedCanOpenEvent
{
public:
    ErrorFrameReceivedEvent();
    uint8_t getType() override;
};

#endif // ERRORFRAME_RECEIVEDEVENT_HPP
