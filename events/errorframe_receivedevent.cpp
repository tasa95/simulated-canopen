#include "errorframe_receivedevent.hpp"
#include "eframe_event.hpp"

ErrorFrameReceivedEvent::ErrorFrameReceivedEvent(){
}


uint8_t ErrorFrameReceivedEvent::getType(){
    return getFrameEventAsInteger(FrameEvent::kError);
}
