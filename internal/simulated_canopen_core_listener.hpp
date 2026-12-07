#ifndef SIMULATED_CAN_OPEN_CORE_LISTENER_HPP
#define SIMULATED_CAN_OPEN_CORE_LISTENER_HPP

#include "abstract/isimulated_canopen_observer.hpp"
#include "abstract/isimulated_canopen_event.hpp"
#include "events/eframe_event.hpp"

#include <map>

class SimulatedCanOpenImpl;

// Built-in observer of a node: answers NMT commands and initialisation SDO requests.
// It is owned by the node it references, so the reference never dangles.
class SimulatedCanOpenCoreListener : public ISimulatedCanOpenObserver {
    public:
    explicit SimulatedCanOpenCoreListener(SimulatedCanOpenImpl &node);
    void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) override;

    private:
    using Handler = void (SimulatedCanOpenCoreListener::*)(ISimulatedCanOpenEvent &event);

    void HandleNmt(ISimulatedCanOpenEvent &event);
    void HandlePdo(ISimulatedCanOpenEvent &event);
    void HandleSdo(ISimulatedCanOpenEvent &event);

    // Dispatch table: one handler per event type. Types absent from it are ignored.
    static const std::map<FrameEvent, Handler> kHandlers;

    SimulatedCanOpenImpl &node_;
};
#endif
