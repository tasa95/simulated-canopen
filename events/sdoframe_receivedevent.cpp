#include "sdoframe_receivedevent.hpp"
#include "eframe_event.hpp"
SdoFrameReceivedEvent::SdoFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id) : m_data(data), frame_can_id(frame_can_id) {}

uint8_t SdoFrameReceivedEvent::GetType() {
    return FrameEventToInteger(FrameEvent::kSdo);
}
const std::vector<uint8_t>& SdoFrameReceivedEvent::GetData() const {
    return m_data;
}



uint16_t SdoFrameReceivedEvent::GetFrameCanId(){
    return frame_can_id;
}


