#include "errorframe_receivedevent.hpp"
#include "eframe_event.hpp"

ErrorFrame_receivedEvent::ErrorFrame_receivedEvent(){
}


uint8_t ErrorFrame_receivedEvent::getType(){
    return getFrameEventAsInteger(eFrameEvent::ERROR);
}
