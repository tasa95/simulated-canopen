#ifndef PDOFRAME_RECEIVEDEVENT_HPP
#define PDOFRAME_RECEIVEDEVENT_HPP


#include "isimulated_canopen_event.hpp"
#include <vector>
#include <cstdint>

class PDOFrameReceivedEvent : public ISimulatedCanOpenEvent {
   public:
    PDOFrameReceivedEvent(uint16_t frameCanId,const std::vector<uint8_t>& data);
    uint8_t getType() override;
    const std::vector<uint8_t>& getData() const;
    uint16_t getFrameCanId() const;

private:
    std::vector<uint8_t> m_data;
    uint16_t m_frameCanId;
};

#endif // PDOFRAME_RECEIVEDEVENT_HPP
