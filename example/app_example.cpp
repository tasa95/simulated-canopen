#include "events/eframe_event.hpp"
#include "events/pdoframe_receivedevent.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include "events/nmtframe_receivedevent.hpp"
#include "simulated_canopen.hpp"
#include "app_example.hpp"
#include <chrono>
#include <iostream>
#include <thread>



AppExample::AppExample(const char* can_interface, uint8_t node_id) {

    simulated_can_open_ = std::make_shared<SimulatedCanOpen>(can_interface, node_id);
    simulated_can_open_->Attach(this);

}

AppExample::~AppExample() {
    Close();
    simulated_can_open_->Detach(this);
    simulated_can_open_.reset();
}

void AppExample::Start(){
    simulated_can_open_->Start();
}

void AppExample::StartCanOpenSimulator(){
    Start();
}

void AppExample::AttachCanOpenSimulatorSubscriber(std::shared_ptr<ISimulatedCanOpenObserver> observer){
    simulated_can_open_->Attach(observer.get());
}

void AppExample::Close(){
    simulated_can_open_->Stop();
}

void AppExample::WaitUntilSimulatedCanOpenIsRunning(){
    std::cout << "Waiting for SimulatedCanOpen to be initialized..." << std::endl;
    while(!simulated_can_open_->IsInitialized()){
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "SimulatedCanOpen is initialized." << std::endl;

}

void AppExample::AddTestFrame(std::shared_ptr<FrameTest> frame_test){
    std::lock_guard<std::mutex> lock(frame_tests_mutex_);
    frame_tests_.push_back(frame_test);
}

std::vector<std::shared_ptr<FrameTest>> AppExample::GetFrameTests(){
    std::lock_guard<std::mutex> lock(frame_tests_mutex_);
    return frame_tests_;
}

void AppExample::Update(std::shared_ptr<ISimulatedCanOpenEvent> event){
    if (!event || event->GetType() != FrameEventToInteger(FrameEvent::kSdo)) {
        return;
    }
    auto* received = dynamic_cast<SdoFrameReceivedEvent*>(event.get());
    if (!received) {
        return;
    }

    std::lock_guard<std::mutex> lock(frame_tests_mutex_);
    for (auto& frame_test : frame_tests_) {
        auto* expected = dynamic_cast<SdoFrameReceivedEvent*>(frame_test->event.get());
        if (frame_test->received || !expected || expected->GetData() != received->GetData()) {
            continue;
        }
        // Request received on 0x600 + node_id -> answer on 0x580 + node_id
        bool send_on_request_id = received->GetFrameCanId() != 0x600;
        simulated_can_open_->SendSdoFrame(frame_test->response,
                                       static_cast<uint8_t>(frame_test->response.size()),
                                       send_on_request_id);
        frame_test->received = true;
        frame_test->frame_promise.set_value(true);
        return;
    }
}
