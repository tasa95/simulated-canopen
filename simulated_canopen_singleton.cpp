#include "simulated_canopen_singleton.hpp"
#include <stdexcept>

std::weak_ptr<SimulatedCanOpen> SimulatedCanOpenSingleton::instance_;

SimulatedCanOpenSingleton::SimulatedCanOpenSingleton() {}
SimulatedCanOpenSingleton::~SimulatedCanOpenSingleton() {}

/**
 * @brief Initialize the SimulatedCanOpenSingleton
 * @param simulatedCanOpen
 * @return SimulatedCanOpen&
 * @throw std::runtime_error if the SimulatedCanOpenSingleton is not initialized
 */
SimulatedCanOpen& SimulatedCanOpenSingleton::init(std::shared_ptr<SimulatedCanOpen> simulatedCanOpen) {
    if (instance_.expired()) {
        instance_ = simulatedCanOpen;
    }

    return SimulatedCanOpenSingleton::instance();
}

/**
 * @brief Access the SimulatedCanOpen instance registered with init()
 * @return SimulatedCanOpen&
 * @throw std::runtime_error if the SimulatedCanOpenSingleton is not initialized
 */
SimulatedCanOpen& SimulatedCanOpenSingleton::instance() {
    auto ptr = instance_.lock();
    if (!ptr) {
        throw std::runtime_error("SimulatedCanOpenSingleton instance is not initialized.");
    }
    return *ptr;
}
