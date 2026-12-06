#ifndef EFRAME_EVENT_HPP
#define EFRAME_EVENT_HPP
#include <cstdint>
enum class FrameEvent : uint8_t { kPdo = 0, kSdo = 1, kNmtMessage = 2, kError = 3 };


constexpr uint8_t getFrameEventAsInteger(FrameEvent event) {
    return static_cast<uint8_t>(event);
}

#endif // EFRAME_EVENT_HPP
