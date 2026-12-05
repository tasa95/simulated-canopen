#ifndef SIMULATED_CAN_OPEN_SUBJECT_HPP
#define SIMULATED_CAN_OPEN_SUBJECT_HPP

#include <vector>
#include "abstract/isimulated_canopen_subject.hpp"
#include "abstract/isimulated_canopen_observer.hpp"
class SimulatedCanOpenSubject: public ISimulatedCanOpenSubject {
public:
    SimulatedCanOpenSubject();
    ~SimulatedCanOpenSubject();

    void Attach(ISimulatedCanOpenObserver * observer) override;
    void Detach(ISimulatedCanOpenObserver * observer) override;
    void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) override;
    void DetachFromAll() override;

private:
    std::vector<ISimulatedCanOpenObserver *> observers_;
};

#endif
