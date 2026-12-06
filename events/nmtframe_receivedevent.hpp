#ifndef NMTFRAME_RECEIVEDEVENT_HPP
#define NMTFRAME_RECEIVEDEVENT_HPP

#include <cstdint>
#include "isimulated_canopen_event.hpp"
#include "enmtmessage.hpp"

class NmtFrameReceivedEvent : public ISimulatedCanOpenEvent {
public:
    NmtFrameReceivedEvent(NmtMessage nmt_message);
    uint8_t GetType() override;
    const NmtMessage& GetData() const;

private:
    NmtMessage nmt_message_;
};

#endif // NMTFRAME_RECEIVEDEVENT_HPP


