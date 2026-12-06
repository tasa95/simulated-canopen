#ifndef PDOFRAME_RECEIVEDEVENT_HPP
#define PDOFRAME_RECEIVEDEVENT_HPP


#include "isimulated_canopen_event.hpp"
#include <vector>
#include <cstdint>

class PdoFrameReceivedEvent : public ISimulatedCanOpenEvent {
   public:
    PdoFrameReceivedEvent(uint16_t frame_can_id,const std::vector<uint8_t>& data);
    uint8_t GetType() override;
    const std::vector<uint8_t>& GetData() const;
    uint16_t GetFrameCanId() const;

private:
    std::vector<uint8_t> data_;
    uint16_t frame_can_id_;
};

#endif // PDOFRAME_RECEIVEDEVENT_HPP
