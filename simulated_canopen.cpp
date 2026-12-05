#include "simulated_canopen.hpp"
#include <cstring>
#include <iomanip>
#include <iostream>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <map>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <vector>
#include "simulated_canopen_singleton.hpp"
#include <cstdint>
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/nmtframe_receivedevent.hpp"
#include "events/errorframe_receivedevent.hpp"
#include <thread>
#include <algorithm>
#include <list>
#include "events/eframe_event.hpp"
#include "abstract/isimulated_canopen_event.hpp"



SimulatedCanOpen::SimulatedCanOpen(const char *can_interface, uint8_t nodeID) : socket_fd(-1), nodeID(nodeID) {
    if (!initializeSocket(can_interface)) {
        std::cerr << "Failed to initialize CAN socket" << std::endl;
    }
    producer_heartbeat_initialized.store(false);
    vendor_id_initialized.store(false);
    product_code_initialized.store(false);
        initialized.store(false);
        revision_number_initialized.store(false);
        serial_number_initialized.store(false);
        device_type_initialized.store(false);
        heartbeat.store(250);
    coreListener = std::make_shared<SimulatedCanOpenCoreListener>();
    Attach(coreListener.get());

}

SimulatedCanOpen::~SimulatedCanOpen(){
    std::wcout << "Destruct CanClient";
    running.store(false);
    if (socket_fd >= 0) {
        close(socket_fd);
    }
    Detach(coreListener.get());
    if(heartbeatThread.joinable())
        heartbeatThread.join();
    if(readingThread.joinable())
        readingThread.join();
    if(runningThread.joinable())
        runningThread.join();


}
    
bool SimulatedCanOpen::initializeSocket(const char *can_interface){
    if (if_nametoindex(can_interface) == 0) {
        std::cerr << "CAN interface " << can_interface << " does not exist" << std::endl;
        return false;
    }
    
    socket_fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (socket_fd < 0) {
        std::cerr << "Error while opening socket" << std::endl;
        return false;
    }

    struct ifreq ifr;
    std::strcpy(ifr.ifr_name, can_interface);
    if (ioctl(socket_fd, SIOCGIFINDEX, &ifr) < 0) {
        std::cerr << "Error getting interface index for " << can_interface << std::endl;
        close(socket_fd);
        return false;
    }

    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(socket_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        std::cerr << "Error in socket bind" << std::endl;
        close(socket_fd);
        socket_fd = -1;
        return false;
    }
    return true;
}

void SimulatedCanOpen::sendHeartbeat()
{
    if (socket_fd < 0) {
        std::cerr << "Socket not initialized" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }

    struct can_frame frame;
    frame.can_id = 0x700 + nodeID;  // Heartbeat message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Heartbeat message has 1 byte of data
    frame.data[0] = static_cast<uint8_t>(currentNmtState.load());

    if (write(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending Heartbeat frame" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }
}

void SimulatedCanOpen::Start(){
    std::list<eNMTStateEnum> heartbeatState = {
        eNMTStateEnum::kOPERATIONAL,
        eNMTStateEnum::kPRE_OPERATIONAL,
        eNMTStateEnum::kSTOPPED,
    };
    if(!sendBootSequence())
    {
        std::cerr << "Cannot boot device" << std::endl;
    }
    runningThread = std::thread([this]() {
        heartbeatThread = std::thread([this]() {
            while (running.load()) {
                sendHeartbeat();
                std::this_thread::sleep_for(std::chrono::milliseconds(heartbeat.load()));
            }
        });
        readingThread = std::thread([this]() {
            while (running.load()) {
                std::shared_ptr<ISimulatedCanOpenEvent> event = std::shared_ptr<ISimulatedCanOpenEvent>(readData());
                delegateSimulatedCanOpenSubject.Notify(event);

            }
        });
            
            std::this_thread::sleep_for(std::chrono::microseconds(100));  // Adjust the sleep duration as needed
    });
}


bool SimulatedCanOpen::sendBootSequence() {
    if (!sendBootUpMessage()) {
        std::cerr << "Failed to send Boot-up message" << std::endl;
        return false;
    }
    running.store(true);
    this->currentNmtState.store(eNMTStateEnum::kPRE_OPERATIONAL);
    std::cout << "SimulatedCanOpen boot sequence completed successfully" << std::endl;
    return true;
}

bool SimulatedCanOpen::sendBootUpMessage() {
    if (socket_fd < 0) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    struct can_frame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.can_id = 0x700 + nodeID;  // Boot-up message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Boot-up message has 1 byte of data
    frame.data[0] = 0x00;                   // Boot-up message data is 0x00

    if (write(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending Boot-up frame" << std::endl;
        return false;
    }

    std::cout << "Boot-up frame sent successfully" << std::endl;
    return true;

}

bool SimulatedCanOpen::isProducerHeartbeatInitialized() const {
    return producer_heartbeat_initialized.load();
}

void SimulatedCanOpen::storeHeartbeat(uint32_t heartbeatValue){
    heartbeat.store(heartbeatValue);
}

void SimulatedCanOpen::setProducerHeartbeatInitializedToDone() {
    producer_heartbeat_initialized.store(true);
}

bool SimulatedCanOpen::isDeviceTypeInitialized() const {
    return device_type_initialized.load();
}

void SimulatedCanOpen::setDeviceTypeInitializedToDone() {
    device_type_initialized.store(true);
}

bool SimulatedCanOpen::isVendorIDInitialized() const {
    return vendor_id_initialized.load();
}

void SimulatedCanOpen::setVendorIDInitializedToDone() {
    vendor_id_initialized.store(true);
}

bool SimulatedCanOpen::isProductCodeInitialized() const {
    return product_code_initialized.load();
}

void SimulatedCanOpen::setProductCodeInitializedToDone() {
    product_code_initialized.store(true);
}

bool SimulatedCanOpen::isRevisionNumberInitialized() const {
    return revision_number_initialized.load();
}

void SimulatedCanOpen::setRevisionNumberInitializedToDone() {
    revision_number_initialized.store(true);

}

bool SimulatedCanOpen::isSerialNumberInitialized() const {
    return serial_number_initialized.load();
}

void SimulatedCanOpen::setSerialNumberInitializedToDone() {
    serial_number_initialized.store(true);
}

bool SimulatedCanOpen::isInitialized() {

    if(!isProducerHeartbeatInitialized() || !isDeviceTypeInitialized() || !isVendorIDInitialized() ||
        !isProductCodeInitialized() || !isRevisionNumberInitialized())
    {
        initialized.store(false);
    }
    else
    {
        initialized.store(true);
    }

    return initialized.load();
}

ISimulatedCanOpenEvent* SimulatedCanOpen::readData() {
    struct can_frame frame;
    fd_set read_fds;

    struct timeval timeout;

    FD_ZERO(&read_fds);
    FD_SET(socket_fd, &read_fds);

    timeout.tv_sec = 10;  // 1 second timeout
    timeout.tv_usec = 0;

    int ret = select(socket_fd + 1, &read_fds, NULL, NULL, &timeout);
    if (ret <= 0) {
        std::cerr << "Timeout or error while waiting for SDO response" << std::endl;
         auto frame =  new ErrorFrame_receivedEvent ();
        return dynamic_cast<ISimulatedCanOpenEvent *>(frame);
    }
    std::vector<uint8_t> response;
    if (read(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) {
        // std::cerr << "Error while reading SDO response" << std::endl;
        auto frame =  new ErrorFrame_receivedEvent ();
        return dynamic_cast<ISimulatedCanOpenEvent *>(frame);
    }
        // Detect SDO, PDO, or NMT Message
        if ((frame.can_id == static_cast<uint>(0x580 + nodeID)) ||
            (frame.can_id == static_cast<uint>(0x600 + nodeID))) {
            
            response.assign(frame.data, frame.data + frame.can_dlc);
            SDOFrameReceivedEvent * resultFrame = nullptr;
            if(frame.can_id == static_cast<uint>(0x580 + nodeID))
            {
                resultFrame = new SDOFrameReceivedEvent(response, 0x580);
            }
           else
            {
                resultFrame = new SDOFrameReceivedEvent(response, 0x600);
            }

            return dynamic_cast<ISimulatedCanOpenEvent *>(resultFrame);
        } else if ((frame.can_id >= 0x180 && frame.can_id <= 0x5FF)) {
            // Handle PDO if needed
            response.assign(frame.data, frame.data + frame.can_dlc);
            auto resultFrame = new PDOFrameReceivedEvent(frame.can_id, response);
            return dynamic_cast<ISimulatedCanOpenEvent *>(resultFrame);
        } else if (frame.can_id == 0x000) {
            // Handle NMT if needed
            response.assign(frame.data, frame.data + frame.can_dlc);
            switch (static_cast<eNMTMessage>(response[0])) {
                case eNMTMessage::kNMT_OP:
                case eNMTMessage::kNMT_STOP:
                case eNMTMessage::kNMT_PREOP:
                case eNMTMessage::kNMT_RESET_APP:
                case eNMTMessage::kNMT_RESET_COMM: {
                    auto resultFrame = new NMTFrameReceivedEvent(static_cast<eNMTMessage>(response[0]));
                    return dynamic_cast<ISimulatedCanOpenEvent *>(resultFrame);
                }
                default:
                    break;
            }
        }
        auto unknownFrame = new ErrorFrame_receivedEvent();
        return dynamic_cast<ISimulatedCanOpenEvent *>(unknownFrame);
}

bool SimulatedCanOpen::sendSDOFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool isUpload) {
    if (socket_fd < 0) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    if (length > 8) {
        std::cerr << "SDO length exceeds 8 bytes" << std::endl;
        return false;
    }

    struct can_frame frame = {}; // Zero-initialize the structure
    frame.can_id = isUpload ? (0x600 + nodeID) : (0x580 + nodeID);
    frame.can_dlc = length;
    std::memcpy(frame.data, dataframe.data(), length);

    std::cout << "SDO frame can_id: 0x" << std::hex << frame.can_id << " data:";
    for (uint8_t i = 0; i < length; ++i) {
        std::cout << ' ' << std::setw(2) << std::setfill('0') << static_cast<int>(frame.data[i]);
    }
    std::cout << std::dec << std::setfill(' ') << std::endl;

    if (write(socket_fd, &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending SDO frame" << std::endl;
        return false;
    }

    std::cout << "SDO frame sent successfully" << std::endl;
    return true;
}

void SimulatedCanOpen::setCurrentNmtState(eNMTStateEnum state){
    currentNmtState.store(state);
}

void SimulatedCanOpen::Stop(){
       running.store(false);
}


void SimulatedCanOpen::Attach(ISimulatedCanOpenObserver * observer){
    delegateSimulatedCanOpenSubject.Attach(observer);
}

void SimulatedCanOpen::Detach(ISimulatedCanOpenObserver * observer){
    delegateSimulatedCanOpenSubject.Detach(observer);
}

void SimulatedCanOpen::Notify(std::shared_ptr<ISimulatedCanOpenEvent> event){
    delegateSimulatedCanOpenSubject.Notify(event);
}

void SimulatedCanOpen::DetachFromAll(){
    delegateSimulatedCanOpenSubject.DetachFromAll();
}
