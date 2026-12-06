#include "pdoframe_receivedevent.hpp"
#include "eframe_event.hpp"

PdoFrameReceivedEvent::PdoFrameReceivedEvent(uint16_t frame_can_id, const std::vector<uint8_t>& data)
    :  data_(data),frame_can_id_(frame_can_id) {}

uint8_t PdoFrameReceivedEvent::GetType() {
    return FrameEventToInteger(FrameEvent::kPdo);
}

const std::vector<uint8_t>& PdoFrameReceivedEvent::GetData() const {
    return data_;
}
uint16_t PdoFrameReceivedEvent::GetFrameCanId() const {
    return frame_can_id_;
}
