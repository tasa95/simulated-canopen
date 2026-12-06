#ifndef NMTFRAME_RECEIVEDEVENT_HPP
#define NMTFRAME_RECEIVEDEVENT_HPP

#include <cstdint>
#include "isimulated_canopen_event.hpp"
#include "enmtmessage.hpp"

class NmtFrameReceivedEvent : public ISimulatedCanOpenEvent {
public:
    NmtFrameReceivedEvent(NmtMessage nmtMessage);
    uint8_t getType() override;
    const NmtMessage& getData() const;

private:
    NmtMessage m_nmtMessage;
};

#endif // NMTFRAME_RECEIVEDEVENT_HPP


