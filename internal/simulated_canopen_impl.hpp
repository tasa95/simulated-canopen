#ifndef SIMULATED_CAN_OPEN_IMPL_HPP
#define SIMULATED_CAN_OPEN_IMPL_HPP

// Internal header: implementation of SimulatedCanOpen (pimpl). Only the library's own sources
// include it; users only see simulated_canopen.hpp, so none of the headers below (SocketCAN,
// threads, mutexes) leak into their code.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include <linux/can.h>
#include "abstract/isimulated_canopen_event.hpp"
#include "abstract/isimulated_canopen_observer.hpp"
#include "events/enmtstate.hpp"
#include "internal/simulated_canopen_core_listener.hpp"
#include "simulated_canopen_subject.hpp"
#include "unique_fd.hpp"

class SimulatedCanOpenImpl {
public:
    SimulatedCanOpenImpl(const char *can_interface, uint8_t nodeID);
    ~SimulatedCanOpenImpl();

    // The heartbeat and reading threads capture `this`: the object must never be copied or moved.
    SimulatedCanOpenImpl(const SimulatedCanOpenImpl &) = delete;
    SimulatedCanOpenImpl &operator=(const SimulatedCanOpenImpl &) = delete;
    SimulatedCanOpenImpl(SimulatedCanOpenImpl &&) = delete;
    SimulatedCanOpenImpl &operator=(SimulatedCanOpenImpl &&) = delete;

    // ---- Used by the SimulatedCanOpen facade ----------------------------------------------

    // Sends the boot-up frame, then starts the heartbeat and reading threads.
    // Returns false if the node is already running or if the boot-up frame cannot be sent.
    bool Start();

    // Stops the heartbeat and reading threads and waits for them to finish: once Stop() returns,
    // no observer is called any more. Called from an observer (i.e. from the reading thread),
    // it only requests the stop, as a thread cannot join itself.
    void Stop();

    void Attach(ISimulatedCanOpenObserver *observer);
    void Detach(ISimulatedCanOpenObserver *observer);
    void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event);
    void DetachFromAll();

    // True once the master has configured every initialisation object
    bool isInitialized() const;

    // Sends an SDO frame: on 0x600 + nodeID if isUpload, on 0x580 + nodeID otherwise
    bool sendSDOFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool isUpload);

    // ---- Used by SimulatedCanOpenCoreListener -----------------------------------------------

    void setCurrentNmtState(eNMTStateEnum state);
    void storeHeartbeat(uint32_t heartbeatValue);

    bool isProducerHeartbeatInitialized() const;
    void setProducerHeartbeatInitializedToDone();
    bool isDeviceTypeInitialized() const;
    void setDeviceTypeInitializedToDone();
    bool isVendorIDInitialized() const;
    void setVendorIDInitializedToDone();
    bool isProductCodeInitialized() const;
    void setProductCodeInitializedToDone();
    bool isRevisionNumberInitialized() const;
    void setRevisionNumberInitializedToDone();
    bool isSerialNumberInitialized() const;
    void setSerialNumberInitializedToDone();

private:
    bool initializeSocket(const char *can_interface);
    bool sendBootSequence();
    bool sendBootUpMessage();
    void sendHeartbeat();
    // Waits for a frame on the CAN socket and returns the matching event (owned by the caller)
    ISimulatedCanOpenEvent *readData();
    // Clears running and wakes both threads up, without waiting for them
    void requestStop();

    struct sockaddr_can addr;
    UniqueFd socket_fd;         // raw CAN socket, closed automatically
    uint8_t nodeID;

    SimulatedCanOpenSubject delegateSimulatedCanOpenSubject;
    std::shared_ptr<SimulatedCanOpenCoreListener> coreListener;
    // Before C++20 a default-constructed std::atomic holds an indeterminate value:
    // every atomic needs an explicit initial value.
    std::atomic<bool> producer_heartbeat_initialized{false};
    std::atomic<bool> device_type_initialized{false};
    std::atomic<bool> vendor_id_initialized{false};
    std::atomic<bool> product_code_initialized{false};
    std::atomic<bool> revision_number_initialized{false};
    std::atomic<bool> serial_number_initialized{false};
    std::atomic<bool> running{false};
    std::mutex lifecycleMutex;  // serialises Start() and Stop()
    std::mutex stopMutex;       // protects the change of running seen by stopCv
    std::condition_variable stopCv;  // wakes the heartbeat thread up on Stop()
    UniqueFd wake_fd;           // eventfd that wakes the reading thread up from select() on Stop()
    std::thread heartbeatThread;
    std::thread readingThread;
    std::atomic<uint32_t> heartbeat{250};
    std::atomic<eNMTStateEnum> currentNmtState{eNMTStateEnum::kINITIALIZING};
};

#endif  // SIMULATED_CAN_OPEN_IMPL_HPP
