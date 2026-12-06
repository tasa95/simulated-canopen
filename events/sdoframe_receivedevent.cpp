#include "sdoframe_receivedevent.hpp"
#include "eframe_event.hpp"
SdoFrameReceivedEvent::SdoFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id) : m_data(data), frame_can_id(frame_can_id) {}

uint8_t SdoFrameReceivedEvent::getType() {
    return getFrameEventAsInteger(FrameEvent::kSdo);
}
const std::vector<uint8_t>& SdoFrameReceivedEvent::getData() const {
    return m_data;
}



uint16_t SdoFrameReceivedEvent::getFrameCanId(){
    return frame_can_id;
}


