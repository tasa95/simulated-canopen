#ifndef SDOFRAME_RECEIVEDEVENT_HPP
#define SDOFRAME_RECEIVEDEVENT_HPP

#include "isimulated_canopen_event.hpp"
#include <vector>
#include <cstdint>

class SdoFrameReceivedEvent : public ISimulatedCanOpenEvent {
   public:
    SdoFrameReceivedEvent(const std::vector<uint8_t>& data, uint32_t frame_can_id);
    uint8_t GetType() override;
    const std::vector<uint8_t>& GetData() const;
    uint16_t GetFrameCanId();

   private:
    std::vector<uint8_t> m_data;
    uint16_t frame_can_id;
};

#endif // SDOFRAME_RECEIVEDEVENT_HPP
