#include "events/nmtframe_receivedevent.hpp"
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/eframe_event.hpp"
#include "internal/simulated_canopen_impl.hpp"
#include "internal/simulated_canopen_core_listener.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

SimulatedCanOpenCoreListener::SimulatedCanOpenCoreListener(SimulatedCanOpenImpl &node) : node_(node) {}

void SimulatedCanOpenCoreListener::Update(std::shared_ptr<ISimulatedCanOpenEvent> event) {
    // Handle the event
    switch(event->GetType()) {
        case static_cast<uint8_t>(FrameEvent::kNmtMessage):{
            NmtFrameReceivedEvent *nmt_event = dynamic_cast<NmtFrameReceivedEvent*>(event.get());
            if (!nmt_event) {
                // GetType() says NMT but the event is of another class: ignore it
                break;
            }
            if(nmt_event->GetData() == NmtMessage::kOperational )
            {
                node_.SetCurrentNmtState(NmtState::kOperational);
            }
            if(nmt_event->GetData() == NmtMessage::kPreOperational )
            {
                node_.SetCurrentNmtState(NmtState::kPreOperational);
            }
            if(nmt_event->GetData() == NmtMessage::kStop )
            {
                node_.SetCurrentNmtState(NmtState::kStopped);
            }
            // Handle NMT message
            break;
        }
        case static_cast<uint8_t>(FrameEvent::kPdo):{



            // Handle PDO
            break;
        }
        case static_cast<uint8_t>(FrameEvent::kSdo):{
            SdoFrameReceivedEvent *sdo_event = dynamic_cast<SdoFrameReceivedEvent*>(event.get());
            if (sdo_event) {
                const std::vector<uint8_t>& frame = sdo_event->GetData();
                if (frame.size() > 0) {
                    // 2B 17 10 00 EE 02 00 00 Producer heartbeat
                    // Process the received SDO frame here
                    // Producer heartbeat
                    if (!node_.IsProducerHeartbeatInitialized() && frame.size() >= 8 && frame[0] == 0x2B &&
                            frame[1] == 0x17 && frame[2] == 0x10 && frame[3] == 0x00) {
                        std::vector<uint8_t> response = {0x60, 0x17, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00};
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdo_event->GetFrameCanId() == 0x600)
                        {
                            node_.SendSdoFrame(response, response.size(),false);
                        }
                        else
                        {
                             node_.SendSdoFrame(response, response.size(),true);
                        }
                        uint32_t heartbeat_value =
                                (static_cast<uint32_t>(frame[4]) | (static_cast<uint32_t>(frame[5]) << 8) |
                                (static_cast<uint32_t>(frame[6]) << 16) | (static_cast<uint32_t>(frame[7]) << 24));
                        node_.StoreHeartbeat(heartbeat_value * 3);
                        node_.SetProducerHeartbeatInitializedToDone();
                        std::cerr << "Producer heartbeat initialized with value:" << (heartbeat_value * 3) << std::endl;
                        return;

                    }

                    // Device type
                    if (!node_.IsDeviceTypeInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x00 &&
                            frame[2] == 0x10 && frame[3] == 0x00 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x00, 0x10, 0x00, 0x92, 0x01, 0x04, 0x00};
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdo_event->GetFrameCanId() == 0x600)
                        {
                            node_.SendSdoFrame(response, response.size(),false);
                        }
                        else
                        {
                             node_.SendSdoFrame(response, response.size(),true);
                        }
                        node_.SetDeviceTypeInitializedToDone();
                        std::cerr << "Device type initialized" << std::endl;
                        return;
                    }

                    // Vendor ID
                    if (!node_.IsVendorIdInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x18 &&
                            frame[2] == 0x10 && frame[3] == 0x01 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x01, 0x78, 0x56, 0x34, 0x12};
                        std::string description = "Response Vendor ID";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdo_event->GetFrameCanId() == 0x600)
                        {
                            node_.SendSdoFrame(response, response.size(),false);
                        }
                        else
                        {
                             node_.SendSdoFrame(response, response.size(),true);
                        }
                        node_.SetVendorIdInitializedToDone();
                        std::cerr << "Vendor ID initialized" << std::endl;
                        return;
                    }

                    // Product code
                    if (!node_.IsProductCodeInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x18 &&
                            frame[2] == 0x10 && frame[3] == 0x02 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x02, 0x01, 0xEF, 0xCD, 0xAB};
                        std::string description = "Response Product code";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdo_event->GetFrameCanId() == 0x600)
                        {
                            node_.SendSdoFrame(response, response.size(),false);
                        }
                        else
                        {
                             node_.SendSdoFrame(response, response.size(),true);
                        }
                        node_.SetProductCodeInitializedToDone();
                        std::cerr << "Product code initialized" << std::endl;
                        return;
                    }

                    // revision number
                    if (!node_.IsRevisionNumberInitialized() && frame.size() >= 8 && frame[0] == 0x40 &&
                            frame[1] == 0x18 && frame[2] == 0x10 && frame[3] == 0x03 && frame[4] == 0x00 &&
                            frame[5] == 0x00 && frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x03, 0x03, 0x02, 0x01, 0x00};
                        std::string description = "Revision number code";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdo_event->GetFrameCanId() == 0x600)
                        {
                            node_.SendSdoFrame(response, response.size(),false);
                        }
                        else
                        {
                             node_.SendSdoFrame(response, response.size(),true);
                        }
                        node_.SetRevisionNumberInitializedToDone();
                        std::cerr << "Revision number initialized" << std::endl;
                        return;
                    }
                }
                // Handle SDO

            }
            break;
        }
        default:{
            // Handle unknown event
            break;
        }
    }
}

