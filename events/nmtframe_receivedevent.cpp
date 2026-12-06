#include "nmtframe_receivedevent.hpp"
#include "eframe_event.hpp"

NmtFrameReceivedEvent::NmtFrameReceivedEvent(NmtMessage nmt_message)
	: nmt_message_(nmt_message) {}

uint8_t NmtFrameReceivedEvent::GetType() {
	return FrameEventToInteger(FrameEvent::kNmtMessage);
}

const NmtMessage& NmtFrameReceivedEvent::GetData() const {
	return nmt_message_;
}


