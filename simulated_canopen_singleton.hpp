#ifndef SIMULATED_CAN_OPEN_SINGLETON_HPP
#define SIMULATED_CAN_OPEN_SINGLETON_HPP

#include "simulated_canopen.hpp"
#include <memory>

class SimulatedCanOpenSingleton {
public:
    static SimulatedCanOpen& init(std::shared_ptr<SimulatedCanOpen> simulatedCanOpen);
    static SimulatedCanOpen& instance();
    SimulatedCanOpenSingleton(const SimulatedCanOpenSingleton&) = delete;
    SimulatedCanOpenSingleton& operator=(const SimulatedCanOpenSingleton&) = delete;
private:
    SimulatedCanOpenSingleton();
    ~SimulatedCanOpenSingleton();
    static std::weak_ptr<SimulatedCanOpen> instance_;
};

#endif // SIMULATED_CAN_OPEN_SINGLETON_HPP
