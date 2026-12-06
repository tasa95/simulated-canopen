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
    SimulatedCanOpenImpl(const char *can_interface, uint8_t node_id);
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
    bool IsInitialized() const;

    // Sends an SDO frame: on 0x600 + node_id_ if is_upload, on 0x580 + node_id_ otherwise
    bool SendSdoFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool is_upload);

    // ---- Used by SimulatedCanOpenCoreListener -----------------------------------------------

    void SetCurrentNmtState(NmtState state);
    void StoreHeartbeat(uint32_t heartbeat_value);

    bool IsProducerHeartbeatInitialized() const;
    void SetProducerHeartbeatInitializedToDone();
    bool IsDeviceTypeInitialized() const;
    void SetDeviceTypeInitializedToDone();
    bool IsVendorIdInitialized() const;
    void SetVendorIdInitializedToDone();
    bool IsProductCodeInitialized() const;
    void SetProductCodeInitializedToDone();
    bool IsRevisionNumberInitialized() const;
    void SetRevisionNumberInitializedToDone();
    bool IsSerialNumberInitialized() const;
    void SetSerialNumberInitializedToDone();

private:
    bool InitializeSocket(const char *can_interface);
    bool SendBootSequence();
    bool SendBootUpMessage();
    void SendHeartbeat();
    // Waits for a frame on the CAN socket and returns the matching event (owned by the caller)
    ISimulatedCanOpenEvent *ReadData();
    // Clears running_ and wakes both threads up, without waiting for them
    void RequestStop();

    struct sockaddr_can addr_;
    UniqueFd socket_fd_;         // raw CAN socket, closed automatically
    uint8_t node_id_;

    SimulatedCanOpenSubject subject_;
    std::shared_ptr<SimulatedCanOpenCoreListener> core_listener_;
    // Before C++20 a default-constructed std::atomic holds an indeterminate value:
    // every atomic needs an explicit initial value.
    std::atomic<bool> producer_heartbeat_initialized_{false};
    std::atomic<bool> device_type_initialized_{false};
    std::atomic<bool> vendor_id_initialized_{false};
    std::atomic<bool> product_code_initialized_{false};
    std::atomic<bool> revision_number_initialized_{false};
    std::atomic<bool> serial_number_initialized_{false};
    std::atomic<bool> running_{false};
    std::mutex lifecycle_mutex_;  // serialises Start() and Stop()
    std::mutex stop_mutex_;       // protects the change of running_ seen by stop_cv_
    std::condition_variable stop_cv_;  // wakes the heartbeat thread up on Stop()
    UniqueFd wake_fd_;           // eventfd that wakes the reading thread up from select() on Stop()
    std::thread heartbeat_thread_;
    std::thread reading_thread_;
    std::atomic<uint32_t> heartbeat_ms_{250};
    std::atomic<NmtState> current_nmt_state_{NmtState::kInitializing};
};

#endif  // SIMULATED_CAN_OPEN_IMPL_HPP
