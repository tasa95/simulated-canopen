#include "events/nmtframe_receivedevent.hpp"
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/eframe_event.hpp"
#include "simulated_canopen_singleton.hpp"
#include "simulated_canopen_core_listener.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

void SimulatedCanOpenCoreListener::Update(std::shared_ptr<ISimulatedCanOpenEvent> event) {
    // Handle the event
    switch(event->getType()) {
        case static_cast<uint8_t>(eFrameEvent::NMT_MESSAGE):{
            NMTFrameReceivedEvent *NmtEvent = dynamic_cast<NMTFrameReceivedEvent*>(event.get());
            if(NmtEvent->getData() == eNMTMessage::kNMT_OP )
            {
                SimulatedCanOpenSingleton::instance().setCurrentNmtState(eNMTStateEnum::kOPERATIONAL);
            }
            if(NmtEvent->getData() == eNMTMessage::kNMT_PREOP )
            {
                SimulatedCanOpenSingleton::instance().setCurrentNmtState(eNMTStateEnum::kPRE_OPERATIONAL);
            }
            if(NmtEvent->getData() == eNMTMessage::kNMT_STOP )
            {
                SimulatedCanOpenSingleton::instance().setCurrentNmtState(eNMTStateEnum::kSTOPPED);
            }
            // Handle NMT message
            break;
        }
        case static_cast<uint8_t>(eFrameEvent::PDO):{



            // Handle PDO
            break;
        }
        case static_cast<uint8_t>(eFrameEvent::SDO):{
            SDOFrameReceivedEvent *sdoEvent = dynamic_cast<SDOFrameReceivedEvent*>(event.get());
            if (sdoEvent) {
                const std::vector<uint8_t>& frame = sdoEvent->getData();
                if (frame.size() > 0) {
                    // 2B 17 10 00 EE 02 00 00 Producer heartbeat
                    // Process the received SDO frame here
                    // Producer heartbeat
                    if (!SimulatedCanOpenSingleton::instance().isProducerHeartbeatInitialized() && frame.size() >= 8 && frame[0] == 0x2B &&
                            frame[1] == 0x17 && frame[2] == 0x10 && frame[3] == 0x00) {
                        std::vector<uint8_t> response = {0x60, 0x17, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00};
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdoEvent->getFrameCanId() == 0x600)
                        {
                            SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),false);
                        }
                        else
                        {
                             SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),true);
                        }
                        uint32_t heartbeatValue =
                                (static_cast<uint32_t>(frame[4]) | (static_cast<uint32_t>(frame[5]) << 8) |
                                (static_cast<uint32_t>(frame[6]) << 16) | (static_cast<uint32_t>(frame[7]) << 24));
                        SimulatedCanOpenSingleton::instance().storeHeartbeat(heartbeatValue * 3);
                        SimulatedCanOpenSingleton::instance().setProducerHeartbeatInitializedToDone();
                        std::cerr << "Producer heartbeat initialized with value:" << (heartbeatValue * 3) << std::endl;
                        return;

                    }

                    // Device type
                    if (!SimulatedCanOpenSingleton::instance().isDeviceTypeInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x00 &&
                            frame[2] == 0x10 && frame[3] == 0x00 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x00, 0x10, 0x00, 0x92, 0x01, 0x04, 0x00};
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdoEvent->getFrameCanId() == 0x600)
                        {
                            SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),false);
                        }
                        else
                        {
                             SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),true);
                        }
                        SimulatedCanOpenSingleton::instance().setDeviceTypeInitializedToDone();
                        std::cerr << "Device type initialized" << std::endl;
                        return;
                    }

                    // Vendor ID
                    if (!SimulatedCanOpenSingleton::instance().isVendorIDInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x18 &&
                            frame[2] == 0x10 && frame[3] == 0x01 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x01, 0x78, 0x56, 0x34, 0x12};
                        std::string description = "Response Vendor ID";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdoEvent->getFrameCanId() == 0x600)
                        {
                            SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),false);
                        }
                        else
                        {
                             SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),true);
                        }
                        SimulatedCanOpenSingleton::instance().setVendorIDInitializedToDone();
                        std::cerr << "Vendor ID initialized" << std::endl;
                        return;
                    }

                    // Product code
                    if (!SimulatedCanOpenSingleton::instance().isProductCodeInitialized() && frame.size() >= 8 && frame[0] == 0x40 && frame[1] == 0x18 &&
                            frame[2] == 0x10 && frame[3] == 0x02 && frame[4] == 0x00 && frame[5] == 0x00 &&
                            frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x02, 0x01, 0xEF, 0xCD, 0xAB};
                        std::string description = "Response Product code";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdoEvent->getFrameCanId() == 0x600)
                        {
                            SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),false);
                        }
                        else
                        {
                             SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),true);
                        }
                        SimulatedCanOpenSingleton::instance().setProductCodeInitializedToDone();
                        std::cerr << "Product code initialized" << std::endl;
                        return;
                    }

                    // revision number
                    if (!SimulatedCanOpenSingleton::instance().isRevisionNumberInitialized() && frame.size() >= 8 && frame[0] == 0x40 &&
                            frame[1] == 0x18 && frame[2] == 0x10 && frame[3] == 0x03 && frame[4] == 0x00 &&
                            frame[5] == 0x00 && frame[6] == 0x00 && frame[7] == 0x00) {
                        std::vector<uint8_t> response = {0x43, 0x18, 0x10, 0x03, 0x03, 0x02, 0x01, 0x00};
                        std::string description = "Revision number code";
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        if(sdoEvent->getFrameCanId() == 0x600)
                        {
                            SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),false);
                        }
                        else
                        {
                             SimulatedCanOpenSingleton::instance().sendSDOFrame(response, response.size(),true);
                        }
                        SimulatedCanOpenSingleton::instance().setRevisionNumberInitializedToDone();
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

