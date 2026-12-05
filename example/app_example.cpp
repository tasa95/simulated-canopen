#include "events/eframe_event.hpp"
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/nmtframe_receivedevent.hpp"
#include "simulated_canopen_singleton.hpp"
#include "app_example.hpp"
#include <chrono>
#include <iostream>
#include <thread>



AppExample::AppExample(const char* canInterface, uint8_t nodeID) {

    simulatedCanOpen = std::make_shared<SimulatedCanOpen>(canInterface, nodeID);
    SimulatedCanOpenSingleton::init(simulatedCanOpen);
    simulatedCanOpen->Attach(this);

}

AppExample::~AppExample() {
    Close();
    simulatedCanOpen->Detach(this);
    simulatedCanOpen.reset();
}

void AppExample::Start(){
    simulatedCanOpen->Start();
}

void AppExample::startCanOpenSimulator(){
    Start();
}

void AppExample::attachCanOpenSimulatorSubscriber(std::shared_ptr<ISimulatedCanOpenObserver> observer){
    simulatedCanOpen->Attach(observer.get());
}

void AppExample::Close(){
    simulatedCanOpen->Stop();
}

void AppExample::WaitUntilSimulatedCanOpenIsRunning(){
    std::cout << "Waiting for SimulatedCanOpen to be initialized..." << std::endl;
    while(!simulatedCanOpen->isInitialized()){
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "SimulatedCanOpen is initialized." << std::endl;

}

void AppExample::addTestFrame(std::shared_ptr<FrameTest> frameTest){
    std::lock_guard<std::mutex> lock(frameTestsMutex);
    frameTests.push_back(frameTest);
}

std::vector<std::shared_ptr<FrameTest>> AppExample::getFrameTests(){
    std::lock_guard<std::mutex> lock(frameTestsMutex);
    return frameTests;
}

void AppExample::Update(std::shared_ptr<ISimulatedCanOpenEvent> event){
    if (!event || event->getType() != getFrameEventAsInteger(eFrameEvent::SDO)) {
        return;
    }
    auto* received = dynamic_cast<SDOFrameReceivedEvent*>(event.get());
    if (!received) {
        return;
    }

    std::lock_guard<std::mutex> lock(frameTestsMutex);
    for (auto& frameTest : frameTests) {
        auto* expected = dynamic_cast<SDOFrameReceivedEvent*>(frameTest->event.get());
        if (frameTest->received || !expected || expected->getData() != received->getData()) {
            continue;
        }
        // Request received on 0x600 + nodeID -> answer on 0x580 + nodeID
        bool sendOnRequestId = received->getFrameCanId() != 0x600;
        simulatedCanOpen->sendSDOFrame(frameTest->response,
                                       static_cast<uint8_t>(frameTest->response.size()),
                                       sendOnRequestId);
        frameTest->received = true;
        frameTest->framePromise.set_value(true);
        return;
    }
}
