#include "nmtframe_receivedevent.hpp"
#include "eframe_event.hpp"

NMTFrameReceivedEvent::NMTFrameReceivedEvent(eNMTMessage nmtMessage)
	: m_nmtMessage(nmtMessage) {}

uint8_t NMTFrameReceivedEvent::getType() {
	return getFrameEventAsInteger(eFrameEvent::NMT_MESSAGE);
}

const eNMTMessage& NMTFrameReceivedEvent::getData() const {
	return m_nmtMessage;
}


