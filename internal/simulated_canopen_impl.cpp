#include "internal/simulated_canopen_impl.hpp"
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
thread_local const SimulatedCanOpenImpl *current_thread_node = nullptr;
}

SimulatedCanOpenImpl::SimulatedCanOpenImpl(const char *can_interface, uint8_t node_id) : node_id_(node_id) {
    if (!InitializeSocket(can_interface)) {
        std::cerr << "Failed to initialize CAN socket" << std::endl;
    }
    wake_fd_.Reset(eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK));
    if (!wake_fd_) {
        std::cerr << "Failed to create the wake-up eventfd" << std::endl;
    }
    core_listener_ = std::make_shared<SimulatedCanOpenCoreListener>(*this);
    Attach(core_listener_.get());
}

SimulatedCanOpenImpl::~SimulatedCanOpenImpl(){
    // Stop, wake up and join the threads first: they use the socket, which can only be closed
    // once they are finished (otherwise select()/read() could run on a closed, or reused, fd).
    // The UniqueFd members close the descriptors afterwards: members are destroyed after the
    // destructor body has run.
    Stop();
    Detach(core_listener_.get());
}
    
bool SimulatedCanOpenImpl::InitializeSocket(const char *can_interface){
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

    std::memset(&addr_, 0, sizeof(addr_));
    addr_.can_family = AF_CAN;
    addr_.can_ifindex = static_cast<int>(ifindex);

    if (bind(sock.Get(), (struct sockaddr *)&addr_, sizeof(addr_)) < 0) {
        std::cerr << "Error in socket bind" << std::endl;
        return false;
    }
    socket_fd_ = std::move(sock);
    return true;
}

void SimulatedCanOpenImpl::SendHeartbeat()
{
    if (!socket_fd_) {
        std::cerr << "Socket not initialized" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }

    struct can_frame frame;
    frame.can_id = 0x700 + node_id_;  // Heartbeat message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Heartbeat message has 1 byte of data
    frame.data[0] = static_cast<uint8_t>(current_nmt_state_.load());

    if (write(socket_fd_.Get(), &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending Heartbeat frame" << std::endl;
        std::cerr << "Cannot send heartbeat" << std::endl;
        return;
    }
}

bool SimulatedCanOpenImpl::Start(){
    std::lock_guard<std::mutex> lock(lifecycle_mutex_);
    if (running_.load()) {
        std::cerr << "SimulatedCanOpen already started" << std::endl;
        return false;
    }
    // Threads of a previous run (stopped with Stop()) must be joined before the
    // std::thread objects are reassigned: assigning a joinable thread calls std::terminate.
    if (heartbeat_thread_.joinable())
        heartbeat_thread_.join();
    if (reading_thread_.joinable())
        reading_thread_.join();

    if (!SendBootSequence()) {
        std::cerr << "Cannot boot device" << std::endl;
        return false;
    }
    // Both threads are created here, on the calling thread: the std::thread objects are only
    // ever written by Start() and joined by the destructor, never concurrently.
    heartbeat_thread_ = std::thread([this]() {
        current_thread_node = this;
        std::unique_lock<std::mutex> lock(stop_mutex_);
        while (running_.load()) {
            lock.unlock();
            SendHeartbeat();
            lock.lock();
            // Interruptible sleep: Stop() wakes it up through stop_cv_
            stop_cv_.wait_for(lock, std::chrono::milliseconds(heartbeat_ms_.load()),
                            [this]() { return !running_.load(); });
        }
    });
    reading_thread_ = std::thread([this]() {
        current_thread_node = this;
        while (running_.load()) {
            std::shared_ptr<ISimulatedCanOpenEvent> event(ReadData());
            if (!running_.load()) {
                break;  // woken up by Stop()
            }
            subject_.Notify(event);
        }
    });
    return true;
}


bool SimulatedCanOpenImpl::SendBootSequence() {
    if (!SendBootUpMessage()) {
        std::cerr << "Failed to send Boot-up message" << std::endl;
        return false;
    }
    running_.store(true);
    this->current_nmt_state_.store(NmtState::kPreOperational);
    std::cout << "SimulatedCanOpen boot sequence completed successfully" << std::endl;
    return true;
}

bool SimulatedCanOpenImpl::SendBootUpMessage() {
    if (!socket_fd_) {
        std::cerr << "Socket not initialized" << std::endl;
        return false;
    }

    struct can_frame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.can_id = 0x700 + node_id_;  // Boot-up message uses CAN ID 0x700 + node ID
    frame.can_dlc = 1;                      // Boot-up message has 1 byte of data
    frame.data[0] = 0x00;                   // Boot-up message data is 0x00

    if (write(socket_fd_.Get(), &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending Boot-up frame" << std::endl;
        return false;
    }

    std::cout << "Boot-up frame sent successfully" << std::endl;
    return true;

}

bool SimulatedCanOpenImpl::IsProducerHeartbeatInitialized() const {
    return producer_heartbeat_initialized_.load();
}

void SimulatedCanOpenImpl::StoreHeartbeat(uint32_t heartbeat_value){
    heartbeat_ms_.store(heartbeat_value);
}

void SimulatedCanOpenImpl::SetProducerHeartbeatInitializedToDone() {
    producer_heartbeat_initialized_.store(true);
}

bool SimulatedCanOpenImpl::IsDeviceTypeInitialized() const {
    return device_type_initialized_.load();
}

void SimulatedCanOpenImpl::SetDeviceTypeInitializedToDone() {
    device_type_initialized_.store(true);
}

bool SimulatedCanOpenImpl::IsVendorIdInitialized() const {
    return vendor_id_initialized_.load();
}

void SimulatedCanOpenImpl::SetVendorIdInitializedToDone() {
    vendor_id_initialized_.store(true);
}

bool SimulatedCanOpenImpl::IsProductCodeInitialized() const {
    return product_code_initialized_.load();
}

void SimulatedCanOpenImpl::SetProductCodeInitializedToDone() {
    product_code_initialized_.store(true);
}

bool SimulatedCanOpenImpl::IsRevisionNumberInitialized() const {
    return revision_number_initialized_.load();
}

void SimulatedCanOpenImpl::SetRevisionNumberInitializedToDone() {
    revision_number_initialized_.store(true);

}

bool SimulatedCanOpenImpl::IsSerialNumberInitialized() const {
    return serial_number_initialized_.load();
}

void SimulatedCanOpenImpl::SetSerialNumberInitializedToDone() {
    serial_number_initialized_.store(true);
}

bool SimulatedCanOpenImpl::IsInitialized() const {
    return IsProducerHeartbeatInitialized() && IsDeviceTypeInitialized() && IsVendorIdInitialized() &&
           IsProductCodeInitialized() && IsRevisionNumberInitialized();
}

ISimulatedCanOpenEvent* SimulatedCanOpenImpl::ReadData() {
    struct can_frame frame;
    fd_set read_fds;

    struct timeval timeout;

    FD_ZERO(&read_fds);
    FD_SET(socket_fd_.Get(), &read_fds);
    if (wake_fd_) {
        FD_SET(wake_fd_.Get(), &read_fds);
    }
    const int max_fd = std::max(socket_fd_.Get(), wake_fd_.Get());

    timeout.tv_sec = 10;  // 1 second timeout
    timeout.tv_usec = 0;

    int ret = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);
    if (ret > 0 && wake_fd_ && FD_ISSET(wake_fd_.Get(), &read_fds)) {
        // Woken up by Stop(): no frame to read
        return new ErrorFrameReceivedEvent();
    }
    if (ret <= 0) {
        std::cerr << "Timeout or error while waiting for SDO response" << std::endl;
         auto frame =  new ErrorFrameReceivedEvent ();
        return dynamic_cast<ISimulatedCanOpenEvent *>(frame);
    }
    std::vector<uint8_t> response;
    if (read(socket_fd_.Get(), &frame, sizeof(frame)) != sizeof(frame)) {
        // std::cerr << "Error while reading SDO response" << std::endl;
        auto frame =  new ErrorFrameReceivedEvent ();
        return dynamic_cast<ISimulatedCanOpenEvent *>(frame);
    }
        // Detect SDO, PDO, or NMT Message
        if ((frame.can_id == static_cast<uint>(0x580 + node_id_)) ||
            (frame.can_id == static_cast<uint>(0x600 + node_id_))) {
            
            response.assign(frame.data, frame.data + frame.can_dlc);
            SdoFrameReceivedEvent * result_frame = nullptr;
            if(frame.can_id == static_cast<uint>(0x580 + node_id_))
            {
                result_frame = new SdoFrameReceivedEvent(response, 0x580);
            }
           else
            {
                result_frame = new SdoFrameReceivedEvent(response, 0x600);
            }

            return dynamic_cast<ISimulatedCanOpenEvent *>(result_frame);
        } else if ((frame.can_id >= 0x180 && frame.can_id <= 0x5FF)) {
            // Handle PDO if needed
            response.assign(frame.data, frame.data + frame.can_dlc);
            auto result_frame = new PdoFrameReceivedEvent(frame.can_id, response);
            return dynamic_cast<ISimulatedCanOpenEvent *>(result_frame);
        } else if (frame.can_id == 0x000 && frame.can_dlc >= 1) {
            // NMT: the command specifier is data[0]; a frame without data is ignored
            response.assign(frame.data, frame.data + frame.can_dlc);
            switch (static_cast<NmtMessage>(response[0])) {
                case NmtMessage::kOperational:
                case NmtMessage::kStop:
                case NmtMessage::kPreOperational:
                case NmtMessage::kResetApp:
                case NmtMessage::kResetComm: {
                    auto result_frame = new NmtFrameReceivedEvent(static_cast<NmtMessage>(response[0]));
                    return dynamic_cast<ISimulatedCanOpenEvent *>(result_frame);
                }
                default:
                    break;
            }
        }
        auto unknown_frame = new ErrorFrameReceivedEvent();
        return dynamic_cast<ISimulatedCanOpenEvent *>(unknown_frame);
}

bool SimulatedCanOpenImpl::SendSdoFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool is_upload) {
    if (!socket_fd_) {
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
    frame.can_id = is_upload ? (0x600 + node_id_) : (0x580 + node_id_);
    frame.can_dlc = length;
    std::memcpy(frame.data, dataframe.data(), length);

    std::cout << "SDO frame can_id: 0x" << std::hex << frame.can_id << " data:";
    for (uint8_t i = 0; i < length; ++i) {
        std::cout << ' ' << std::setw(2) << std::setfill('0') << static_cast<int>(frame.data[i]);
    }
    std::cout << std::dec << std::setfill(' ') << std::endl;

    if (write(socket_fd_.Get(), &frame, sizeof(frame)) != sizeof(frame)) {
        std::cerr << "Error while sending SDO frame" << std::endl;
        return false;
    }

    std::cout << "SDO frame sent successfully" << std::endl;
    return true;
}

void SimulatedCanOpenImpl::SetCurrentNmtState(NmtState state){
    current_nmt_state_.store(state);
}

void SimulatedCanOpenImpl::RequestStop(){
    {
        // Change running_ under stop_mutex_ so that the heartbeat thread cannot miss the notification
        std::lock_guard<std::mutex> lock(stop_mutex_);
        running_.store(false);
    }
    stop_cv_.notify_all();
    if (wake_fd_) {
        const uint64_t one = 1;
        if (write(wake_fd_.Get(), &one, sizeof(one)) != sizeof(one)) {
            std::cerr << "Failed to wake the reading thread up" << std::endl;
        }
    }
}

void SimulatedCanOpenImpl::Stop(){
    if (current_thread_node == this) {
        // Called from an observer: a thread cannot join itself
        RequestStop();
        return;
    }
    std::lock_guard<std::mutex> lock(lifecycle_mutex_);
    RequestStop();
    if (heartbeat_thread_.joinable())
        heartbeat_thread_.join();
    if (reading_thread_.joinable())
        reading_thread_.join();
    // Consume the wake-up so that a later Start() does not return from select() immediately
    if (wake_fd_) {
        uint64_t value;
        if (read(wake_fd_.Get(), &value, sizeof(value)) < 0) {
            // EAGAIN: nothing to consume
        }
    }
}


void SimulatedCanOpenImpl::Attach(ISimulatedCanOpenObserver * observer){
    subject_.Attach(observer);
}

void SimulatedCanOpenImpl::Detach(ISimulatedCanOpenObserver * observer){
    subject_.Detach(observer);
}

void SimulatedCanOpenImpl::Notify(std::shared_ptr<ISimulatedCanOpenEvent> event){
    subject_.Notify(event);
}

void SimulatedCanOpenImpl::DetachFromAll(){
    subject_.DetachFromAll();
}
