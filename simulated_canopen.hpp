#ifndef SIMULATED_CAN_OPEN
#define SIMULATED_CAN_OPEN
#include "abstract/isimulated_canopen_subject.hpp"
#include "simulated_canopen_subject.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <vector>
#include <thread>
#include "events/enmtstate.hpp"
#include "unique_fd.hpp"
#include "simulated_canopen_core_listener.hpp"

class SimulatedCanOpen : public ISimulatedCanOpenSubject {
public:
    // A node needs a CAN interface and a node ID: there is no default constructor
    SimulatedCanOpen(const char *can_interface, uint8_t nodeID);
    
    ~SimulatedCanOpen();

    // Neither copyable nor movable: the heartbeat and reading threads capture `this`, so a copy
    // or a moved-from object would leave them running on the wrong object. The socket and the
    // threads cannot be shared or transferred either.
    SimulatedCanOpen(const SimulatedCanOpen &) = delete;
    SimulatedCanOpen &operator=(const SimulatedCanOpen &) = delete;
    SimulatedCanOpen(SimulatedCanOpen &&) = delete;
    SimulatedCanOpen &operator=(SimulatedCanOpen &&) = delete;

    // Sends the boot-up frame, then starts the heartbeat and reading threads.
    // Returns false if the node is already running or if the boot-up frame cannot be sent.
    bool Start();

    // Stops the heartbeat and reading threads and waits for them to finish: once Stop() returns,
    // no observer is called any more. Called from an observer (i.e. from the reading thread),
    // it only requests the stop, as a thread cannot join itself.
    void Stop();

    // Attaches an observer to receive CANopen events
    void Attach(ISimulatedCanOpenObserver * observer) override;

    // Detaches an observer from receiving CANopen events
    void Detach(ISimulatedCanOpenObserver * observer) override;

    // Notifies all attached observers of an event
    void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) override;

    // Detaches all observers
    void DetachFromAll() override;

    // Initializes the CAN socket with the given interface name
    bool initializeSocket(const char *can_interface);

    // Checks if the producer heartbeat is initialized
    bool isProducerHeartbeatInitialized() const;



    // Sends an SDO download response with the given data frame and length
    // 0x580
    bool sendSDOFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool isUpload);

    // Stores the heartbeat value
    void storeHeartbeat(uint32_t heartbeatValue);

    // Marks producer heartbeat as initialized
    void setProducerHeartbeatInitializedToDone();

    // Checks if device type is initialized
    bool isDeviceTypeInitialized() const;

    // Marks device type as initialized
    void setDeviceTypeInitializedToDone();

    // Checks if vendor ID is initialized
    bool isVendorIDInitialized() const;

    // Marks vendor ID as initialized
    void setVendorIDInitializedToDone();

    // Checks if product code is initialized
    bool isProductCodeInitialized() const;

    // Marks product code as initialized
    void setProductCodeInitializedToDone();

    // Checks if revision number is initialized
    bool isRevisionNumberInitialized() const;

    // Marks revision number as initialized
    void setRevisionNumberInitializedToDone();

    // Checks if serial number is initialized
    bool isSerialNumberInitialized() const;

    // Marks serial number as initialized
    void setSerialNumberInitializedToDone();

    // Reads data from the CAN socket and returns an event
    ISimulatedCanOpenEvent* readData();

    // Sets the current NMT state
    void setCurrentNmtState(eNMTStateEnum state);

    // Sends a heartbeat message
    void sendHeartbeat();

    bool sendBootSequence();
    bool sendBootUpMessage();
    bool isInitialized();

private:
    // Clears running and wakes both threads up, without waiting for them
    void requestStop();
public:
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
    std::atomic<bool> initialized{false};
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
#endif
