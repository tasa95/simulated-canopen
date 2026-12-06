#include "pdoframe_receivedevent.hpp"
#include "eframe_event.hpp"

PdoFrameReceivedEvent::PdoFrameReceivedEvent(uint16_t frameCanId, const std::vector<uint8_t>& data)
    :  m_data(data),m_frameCanId(frameCanId) {}

uint8_t PdoFrameReceivedEvent::GetType() {
    return FrameEventToInteger(FrameEvent::kPdo);
}

const std::vector<uint8_t>& PdoFrameReceivedEvent::GetData() const {
    return m_data;
}
uint16_t PdoFrameReceivedEvent::GetFrameCanId() const {
    return m_frameCanId;
}
