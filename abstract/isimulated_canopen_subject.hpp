#ifndef ISIMULATED_CAN_OPEN_SUBJECT_HPP
#define ISIMULATED_CAN_OPEN_SUBJECT_HPP
#include <memory>
class ISimulatedCanOpenObserver;
class ISimulatedCanOpenEvent;
/*****************************************************************************/
/*                 C L A S S    D E F I N I T I O N                          */
/*****************************************************************************/

class ISimulatedCanOpenSubject {
   public:
    virtual ~ISimulatedCanOpenSubject() = default;

    /**
     * @brief Attach : attach an observer to the subject
     * @param observer
     */
    virtual void Attach(ISimulatedCanOpenObserver * observer) = 0;
    /**
     * @brief Detach : detach an observer to the subject
     */
    virtual void Detach(ISimulatedCanOpenObserver * observer) = 0;
    /**
     * @brief Notify : notify a subject that a change happened
     * @param event
     */
    virtual void Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) = 0;

    virtual void DetachFromAll() = 0;
};

#endif  // ISIMULATED_CAN_OPEN_SUBJECT_HPP
