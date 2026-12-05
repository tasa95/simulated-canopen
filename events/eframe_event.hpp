#ifndef EFRAME_EVENT_HPP
#define EFRAME_EVENT_HPP
#include <cstdint>
enum class eFrameEvent : uint8_t { PDO = 0, SDO = 1, NMT_MESSAGE = 2, ERROR = 3 };


constexpr uint8_t getFrameEventAsInteger(eFrameEvent event) {
    return static_cast<uint8_t>(event);
}

#endif // EFRAME_EVENT_HPP
