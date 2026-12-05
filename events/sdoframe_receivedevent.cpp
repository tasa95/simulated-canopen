#include "sdoframe_receivedevent.hpp"
#include "eframe_event.hpp"
SDOFrameReceivedEvent::SDOFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id) : m_data(data), frame_can_id(frame_can_id) {}

uint8_t SDOFrameReceivedEvent::getType() {
    return getFrameEventAsInteger(eFrameEvent::SDO);
}
const std::vector<uint8_t>& SDOFrameReceivedEvent::getData() const {
    return m_data;
}



uint16_t SDOFrameReceivedEvent::getFrameCanId(){
    return frame_can_id;
}


