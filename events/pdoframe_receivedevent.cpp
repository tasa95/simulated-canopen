#include "pdoframe_receivedevent.hpp"
#include "eframe_event.hpp"

PdoFrameReceivedEvent::PdoFrameReceivedEvent(uint16_t frameCanId, const std::vector<uint8_t>& data)
    :  m_data(data),m_frameCanId(frameCanId) {}

uint8_t PdoFrameReceivedEvent::getType() {
    return getFrameEventAsInteger(FrameEvent::kPdo);
}

const std::vector<uint8_t>& PdoFrameReceivedEvent::getData() const {
    return m_data;
}
uint16_t PdoFrameReceivedEvent::getFrameCanId() const {
    return m_frameCanId;
}
