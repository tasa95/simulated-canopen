#ifndef SIMULATED_CAN_OPEN_SUBJECT_HPP
#define SIMULATED_CAN_OPEN_SUBJECT_HPP

#include <mutex>
#include <vector>
#include "abstract/isimulated_canopen_subject.hpp"
#include "abstract/isimulated_canopen_observer.hpp"

// Thread-safe list of observers.
//
// Notify() runs on the reading thread while Attach()/Detach() are usually called from the
// test thread: every access to observers_ is protected by mutex_. The mutex is held while the
// observers are notified, so once Detach() returns the detached observer is no longer being
// called and can be destroyed. The mutex is recursive so that an observer may call Attach() or
// Detach() from its Update(); Notify() iterates over a snapshot so that such a call does not
// invalidate the iteration.
class SimulatedCanOpenSubject: public ISimulatedCanOpenSubject {
public:
    SimulatedCanOpenSubject();
    ~SimulatedCanOpenSubject();

    void Attach(ISimulatedCanOpenObserver * observer) override;
    void Detach(ISimulatedCanOpenObserver * observer) override;
    void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) override;
    void DetachFromAll() override;

private:
    std::recursive_mutex mutex_;
    std::vector<ISimulatedCanOpenObserver *> observers_;
};

#endif
