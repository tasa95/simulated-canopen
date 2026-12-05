#include "simulated_canopen_subject.hpp"
#include <algorithm>

SimulatedCanOpenSubject::SimulatedCanOpenSubject() = default;

SimulatedCanOpenSubject::~SimulatedCanOpenSubject() {
	DetachFromAll();
}

void SimulatedCanOpenSubject::Attach(ISimulatedCanOpenObserver * observer) {
    if (observer) {
        auto it = std::find_if(
            observers_.begin(),
            observers_.end(),
            [observer](ISimulatedCanOpenObserver* o) {
                return o == observer;
            }
        );
        if (it == observers_.end()) {
            observers_.push_back(observer);
        }
    }
}

void SimulatedCanOpenSubject::Detach(ISimulatedCanOpenObserver * observer) {
    observers_.erase(
        std::remove_if(
            observers_.begin(),
            observers_.end(),
            [observer](ISimulatedCanOpenObserver* o) {
                return o == observer;
            }
        ),
        observers_.end()
    );
}

void SimulatedCanOpenSubject::Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) {
    for (auto observer : observers_) {
        if (observer) {
            observer->Update(event);
		}
	}
}

void SimulatedCanOpenSubject::DetachFromAll() {
	observers_.clear();
}
