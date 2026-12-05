#include "pdoframe_receivedevent.hpp"
#include "eframe_event.hpp"

PDOFrameReceivedEvent::PDOFrameReceivedEvent(uint16_t frameCanId, const std::vector<uint8_t>& data)
    :  m_data(data),m_frameCanId(frameCanId) {}

uint8_t PDOFrameReceivedEvent::getType() {
    return getFrameEventAsInteger(eFrameEvent::PDO);
}

const std::vector<uint8_t>& PDOFrameReceivedEvent::getData() const {
    return m_data;
}
uint16_t PDOFrameReceivedEvent::getFrameCanId() const {
    return m_frameCanId;
}
