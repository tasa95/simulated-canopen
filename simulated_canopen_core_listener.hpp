#ifndef SIMULATED_CAN_OPEN_CORE_LISTENER_HPP
#define SIMULATED_CAN_OPEN_CORE_LISTENER_HPP

#include "abstract/isimulated_canopen_observer.hpp"
#include "abstract/isimulated_canopen_event.hpp"
class SimulatedCanOpenCoreListener : public ISimulatedCanOpenObserver {
    public:
    void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) override;

};
#endif
