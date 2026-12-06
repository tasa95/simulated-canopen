#include "simulated_canopen.hpp"
#include "internal/simulated_canopen_impl.hpp"

// Every member forwards to the implementation (pimpl).

SimulatedCanOpen::SimulatedCanOpen(const char *can_interface, uint8_t nodeID)
    : impl_(std::make_unique<SimulatedCanOpenImpl>(can_interface, nodeID)) {}

// Here SimulatedCanOpenImpl is complete, so std::unique_ptr can destroy it
SimulatedCanOpen::~SimulatedCanOpen() = default;

bool SimulatedCanOpen::Start() {
    return impl_->Start();
}

void SimulatedCanOpen::Stop() {
    impl_->Stop();
}

void SimulatedCanOpen::Attach(ISimulatedCanOpenObserver *observer) {
    impl_->Attach(observer);
}

void SimulatedCanOpen::Detach(ISimulatedCanOpenObserver *observer) {
    impl_->Detach(observer);
}

void SimulatedCanOpen::Notify(std::shared_ptr<ISimulatedCanOpenEvent> event) {
    impl_->Notify(std::move(event));
}

void SimulatedCanOpen::DetachFromAll() {
    impl_->DetachFromAll();
}

bool SimulatedCanOpen::IsInitialized() const {
    return impl_->IsInitialized();
}

bool SimulatedCanOpen::SendSdoFrame(std::vector<uint8_t> &dataframe, uint8_t length, bool isUpload) {
    return impl_->SendSdoFrame(dataframe, length, isUpload);
}
