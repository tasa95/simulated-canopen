#include "nmtframe_receivedevent.hpp"
#include "eframe_event.hpp"

NmtFrameReceivedEvent::NmtFrameReceivedEvent(NmtMessage nmtMessage)
	: m_nmtMessage(nmtMessage) {}

uint8_t NmtFrameReceivedEvent::GetType() {
	return FrameEventToInteger(FrameEvent::kNmtMessage);
}

const NmtMessage& NmtFrameReceivedEvent::GetData() const {
	return m_nmtMessage;
}


