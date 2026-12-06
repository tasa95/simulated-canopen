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
#include <sys/eventfd.h>
#include <vector>
#include <cstdint>
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/nmtframe_receivedevent.hpp"
#include "events/errorframe_receivedevent.hpp"
#include <thread>
#include <algorithm>
#include "events/eframe_event.hpp"
#include "abstract/isimulated_canopen_event.hpp"


namespace {
// Node whose heartbeat or reading thread is the current thread (nullptr on any other thread).
// Lets Stop() detect that it is called from one of the node's own threads without reading the
// std::thread objects, which Start() may still be assigning when the thread starts running.
thread_local const SimulatedCanOpen *currentThreadNode = nullptr;
}

SimulatedCanOpen::SimulatedCanOpen(const char *can_interface, uint8_t nodeID) : nodeID(nodeID) {
    if (!initializeSocket(can_interface)) {
        std::cerr << "Failed to initialize CAN socket" << std::endl;
    }
    wake_fd.reset(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK));
    if (!wake_fd) {
        std::cerr << "Failed to create the wake-up eventfd" << std::endl;
    }
    coreListener = std::make_shared<SimulatedCanOpenCoreListener>(*this);
    Attach(coreListener.get());
}

SimulatedCanOpen::~SimulatedCanOpen(){
    std::wcout << "Destruct CanClient";
    // Stop, wake up and join the threads first: they use the socket, which can only be closed
    // once they are finished (otherwise select()/read() could run on a closed, or reused, fd).
    // The UniqueFd members close the descriptors afterwards: members are destroyed after the
    // destructor body has run.
    Stop();
    Detach(coreListener.get());
}
    
bool SimulatedCanOpen::initializeSocket(const char *can_interface){
    // if_nametoindex() gives the interface index directly: no SIOCGIFINDEX ioctl, hence no copy
    // of the name into the fixed-size ifr_name buffer (IFNAMSIZ = 16 bytes). It also rejects
    // names that are too long.
    const unsigned int ifindex = if_nametoindex(can_interface);
    if (ifindex == 0) {
        std::cerr << "CAN interface " << can_interface << " does not exist" << std::endl;
        return false;
    }

    // Local owner until the socket is fully set up: every error path below closes it on return
    UniqueFd sock(socket(PF_CAN, SOCK_RAW, CAN_RAW));
    if (!sock) {
        std::cerr << "Error while opening socket" << std::endl;
        return false;
    }

    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = static_cast<int>(ifindex);

    if (bind(sock.get(), (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        std::cerr << "Error in socket bind" << std::endl;
        return false;
    }
    socket_fd = std::move(sock);
    return true;
}

void SimulatedCanOpen::sendHeartbeat()
{
    if (!socket_fd) {
        std::cerr << "Socket not initialized" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }

    struct can_frame frame;
    frame.can_id = 0x700 + nodeID;  // Heartbeat message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Heartbeat message has 1 byte of data
    frame.data[0] = static_cast<uint8_t>(currentNmtState.load());

    if (write(socket_fd.get(), &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending Heartbeat frame" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }
}

bool SimulatedCanOpen::Start(){
    std::lock_guard<std::mutex> lock(lifecycleMutex);
    if (running.load()) {
        std::cerr << "SimulatedCanOpen already started" << std::endl;
        return false;
    }
    // Threads of a previous run (stopped with Stop()) must be joined before the
    // std::thread objects are reassigned: assigning a joinable thread calls std::terminate.
    if (heartbeatThread.joinable())
        heartbeatThread.join();
    if (readingThread.joinable())
        readingThread.join();

    if (!sendBootSequence()) {
        std::cerr << "Cannot boot device" << std::endl;
        return false;
    }
    // Both threads are created here, on the calling thread: the std::thread objects are only
    // ever written by Start() and joined by the destructor, never concurrently.
    heartbeatThread = std::thread([this]() {
        currentThreadNode = this;
        std::unique_lock<std::mutex> lock(stopMutex);
        while (running.load()) {
            lock.unlock();
            sendHeartbeat();
            lock.lock();
            // Interruptible sleep: Stop() wakes it up through stopCv
            stopCv.wait_for(lock, std::chrono::milliseconds(heartbeat.load()),
                            [this]() { return !running.load(); });
        }
    });
    readingThread = std::thread([this]() {
        currentThreadNode = this;
        while (running.load()) {
            std::shared_ptr<ISimulatedCanOpenEvent> event(readData());
            if (!running.load()) {
                break;  // woken up by Stop()
            }
            delegateSimulatedCanOpenSubject.Notify(event);
        }
    });
    return true;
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
    if (!socket_fd) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    struct can_frame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.can_id = 0x700 + nodeID;  // Boot-up message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Boot-up message has 1 byte of data
    frame.data[0] = 0x00;                   // Boot-up message data is 0x00

    if (write(socket_fd.get(), &frame, sizeof(frame)) != sizeof(frame)) {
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
    FD_SET(socket_fd.get(), &read_fds);
    if (wake_fd) {
        FD_SET(wake_fd.get(), &read_fds);
    }
    const int max_fd = std::max(socket_fd.get(), wake_fd.get());

    timeout.tv_sec = 10;  // 1 second timeout
    timeout.tv_usec = 0;

    int ret = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);
    if (ret > 0 && wake_fd && FD_ISSET(wake_fd.get(), &read_fds)) {
        // Woken up by Stop(): no frame to read
        return new ErrorFrame_receivedEvent();
    }
    if (ret <= 0) {
        std::cerr << "Timeout or error while waiting for SDO response" << std::endl;
         auto frame =  new ErrorFrame_receivedEvent ();
        return dynamic_cast<ISimulatedCanOpenEvent *>(frame);
    }
    std::vector<uint8_t> response;
    if (read(socket_fd.get(), &frame, sizeof(frame)) != sizeof(frame)) {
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
        } else if (frame.can_id == 0x000 && frame.can_dlc >= 1) {
            // NMT: the command specifier is data[0]; a frame without data is ignored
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
    if (!socket_fd) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    if (length > 8) {
        std::cerr << "SDO length exceeds 8 bytes" << std::endl;
        return false;
    }

    if (length > dataframe.size()) {
        std::cerr << "SDO length exceeds the size of the data" << std::endl;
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

    if (write(socket_fd.get(), &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending SDO frame" << std::endl;
        return false;
    }

    std::cout << "SDO frame sent successfully" << std::endl;
    return true;
}

void SimulatedCanOpen::setCurrentNmtState(eNMTStateEnum state){
    currentNmtState.store(state);
}

void SimulatedCanOpen::requestStop(){
    {
        // Change running under stopMutex so that the heartbeat thread cannot miss the notification
        std::lock_guard<std::mutex> lock(stopMutex);
        running.store(false);
    }
    stopCv.notify_all();
    if (wake_fd) {
        const uint64_t one = 1;
        if (write(wake_fd.get(), &one, sizeof(one)) != sizeof(one)) {
            std::cerr << "Failed to wake the reading thread up" << std::endl;
        }
    }
}

void SimulatedCanOpen::Stop(){
    if (currentThreadNode == this) {
        // Called from an observer: a thread cannot join itself
        requestStop();
        return;
    }
    std::lock_guard<std::mutex> lock(lifecycleMutex);
    requestStop();
    if (heartbeatThread.joinable())
        heartbeatThread.join();
    if (readingThread.joinable())
        readingThread.join();
    // Consume the wake-up so that a later Start() does not return from select() immediately
    if (wake_fd) {
        uint64_t value;
        if (read(wake_fd.get(), &value, sizeof(value)) < 0) {
            // EAGAIN: nothing to consume
        }
    }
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
