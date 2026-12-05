#ifndef ISIMULATED_CAN_OPEN_OBSERVER_HPP
#define ISIMULATED_CAN_OPEN_OBSERVER_HPP

#include "isimulated_canopen_event.hpp"
#include <memory>
class ISimulatedCanOpenObserver {
public:
    virtual ~ISimulatedCanOpenObserver() = default;

    /**
     * @brief Update : function called to Update an Observer
     * @param event
     */
    virtual void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) = 0;
};

#endif  // ISIMULATED_CAN_OPEN_OBSERVER_HPP
