#ifndef SDOFRAME_RECEIVEDEVENT_HPP
#define SDOFRAME_RECEIVEDEVENT_HPP

#include "isimulated_canopen_event.hpp"
#include <vector>
#include <cstdint>

class SDOFrameReceivedEvent : public ISimulatedCanOpenEvent {
   public:
    SDOFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id);
    uint8_t getType() override;
    const std::vector<uint8_t>& getData() const;
    uint16_t getFrameCanId();

   private:
    std::vector<uint8_t> m_data;
    uint16_t frame_can_id;
};

#endif // SDOFRAME_RECEIVEDEVENT_HPP
