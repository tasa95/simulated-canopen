#ifndef NMTFRAME_RECEIVEDEVENT_HPP
#define NMTFRAME_RECEIVEDEVENT_HPP

#include <cstdint>
#include "isimulated_canopen_event.hpp"
#include "enmtmessage.hpp"

class NMTFrameReceivedEvent : public ISimulatedCanOpenEvent {
public:
    NMTFrameReceivedEvent(eNMTMessage nmtMessage);
    uint8_t getType() override;
    const eNMTMessage& getData() const;

private:
    eNMTMessage m_nmtMessage;
};

#endif // NMTFRAME_RECEIVEDEVENT_HPP


