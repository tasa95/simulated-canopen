#include "nmtframe_receivedevent.hpp"
#include "eframe_event.hpp"

NmtFrameReceivedEvent::NmtFrameReceivedEvent(NmtMessage nmtMessage)
	: m_nmtMessage(nmtMessage) {}

uint8_t NmtFrameReceivedEvent::getType() {
	return getFrameEventAsInteger(FrameEvent::kNmtMessage);
}

const NmtMessage& NmtFrameReceivedEvent::getData() const {
	return m_nmtMessage;
}


