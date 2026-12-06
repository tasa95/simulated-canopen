#include "sdoframe_receivedevent.hpp"
#include "eframe_event.hpp"
SdoFrameReceivedEvent::SdoFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id) : data_(data), frame_can_id_(frame_can_id) {}

uint8_t SdoFrameReceivedEvent::GetType() {
    return FrameEventToInteger(FrameEvent::kSdo);
}
const std::vector<uint8_t>& SdoFrameReceivedEvent::GetData() const {
    return data_;
}



uint16_t SdoFrameReceivedEvent::GetFrameCanId(){
    return frame_can_id_;
}


