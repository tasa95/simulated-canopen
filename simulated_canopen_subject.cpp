#include "simulated_canopen_subject.hpp"
#include <algorithm>

SimulatedCanOpenSubject::SimulatedCanOpenSubject() = default;

SimulatedCanOpenSubject::~SimulatedCanOpenSubject() {
    DetachFromAll();
}

void SimulatedCanOpenSubject::Attach(ISimulatedCanOpenObserver * observer) {
    if (!observer) {
        return;
    }
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end()) {
        observers_.push_back(observer);
    }
}

void SimulatedCanOpenSubject::Detach(ISimulatedCanOpenObserver * observer) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void SimulatedCanOpenSubject::Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    // Snapshot: an observer may Attach()/Detach() from its Update()
    const std::vector<ISimulatedCanOpenObserver *> snapshot = observers_;
    for (auto observer : snapshot) {
        // Skip an observer detached by a previous Update() of this notification
        if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) {
            observer->Update(event);
        }
    }
}

void SimulatedCanOpenSubject::DetachFromAll() {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    observers_.clear();
}
