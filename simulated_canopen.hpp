#ifndef SIMULATED_CAN_OPEN
#define SIMULATED_CAN_OPEN

#include <cstdint>
#include <memory>
#include <vector>
#include "abstract/isimulated_canopen_event.hpp"
#include "abstract/isimulated_canopen_observer.hpp"
#include "abstract/isimulated_canopen_subject.hpp"

// Implementation, defined in internal/simulated_canopen_impl.hpp (pimpl idiom)
class SimulatedCanOpenImpl;

// Simulated CANopen slave node on a SocketCAN interface.
//
// This header only holds the public API. The whole state (socket, threads, mutexes...) lives in
// SimulatedCanOpenImpl, reached through an opaque pointer: users neither see nor depend on it,
// and changing it recompiles the library only, not their code.
class SimulatedCanOpen : public ISimulatedCanOpenSubject {
public:
    SimulatedCanOpen(const char *can_interface, uint8_t node_id);

    // Defined in the .cpp file, where SimulatedCanOpenImpl is a complete type: std::unique_ptr
    // can only delete a complete type.
    ~SimulatedCanOpen() override;

    // Neither copyable nor movable: a SimulatedCanOpen always owns a running-capable node.
    // (The threads capture the Impl, which stays in place, so a move would be possible; it is
    // not offered, to avoid a moved-from object with a null Impl.)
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

    // Attaches an observer to receive CANopen events (called on the reading thread)
    void Attach(ISimulatedCanOpenObserver *observer) override;

    // Detaches an observer: once it returns, the observer is no longer called
    void Detach(ISimulatedCanOpenObserver *observer) override;

    // Notifies all attached observers of an event
    void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) override;

    // Detaches all observers
    void DetachFromAll() override;

    // True once the master has configured every initialisation object
    bool IsInitialized() const;

    // Sends an SDO frame: on 0x600 + node_id if is_upload, on 0x580 + node_id otherwise
    bool SendSdoFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool is_upload);

private:
    std::unique_ptr<SimulatedCanOpenImpl> impl_;
};

#endif
