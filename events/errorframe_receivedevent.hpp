#ifndef ERRORFRAME_RECEIVEDEVENT_HPP
#define ERRORFRAME_RECEIVEDEVENT_HPP
#include "isimulated_canopen_event.hpp"
#include <cstdint>


class ErrorFrame_receivedEvent : public ISimulatedCanOpenEvent
{
public:
    ErrorFrame_receivedEvent();
    uint8_t getType() override;
};

#endif // ERRORFRAME_RECEIVEDEVENT_HPP
