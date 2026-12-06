#include "app_example.hpp"
#include "events/sdoframe_receivedevent.hpp"
#include <chrono>
#include <future>
#include <iostream>

int main(int argc, char* argv[]) {
    const char* canInterface = argc > 1 ? argv[1] : CAN_IFACE;

    std::shared_ptr<FrameTest> frameTest = std::make_shared<FrameTest>();
    std::vector<uint8_t> expectedData = {0x2F,
        static_cast<uint8_t>(0x1000), // only low bytes of index
        static_cast<uint8_t>(static_cast<uint16_t>(0x1000) >> 8 ), // high bytes of index so 0x10
        static_cast<uint8_t>(0x00), // subindex
        static_cast<uint8_t>(0x00), // data byte 0
        0x00,
        0x00,
        0x00};
    std::vector<uint8_t> responseData = {0x60,
        static_cast<uint8_t>(0x1000),
        static_cast<uint8_t>( static_cast<uint16_t>(0x1000) >> 8),
        static_cast<uint8_t>(0x00),
        0x00,
        0x00,
        0x00,
        0x00};

    frameTest->event = std::make_shared<SdoFrameReceivedEvent>(expectedData, 0x600);
    frameTest->response = responseData;
    std::future<bool> frameReceived = frameTest->framePromise.get_future();

    AppExample app(canInterface, NODE_ID);
    app.addTestFrame(frameTest);
    app.Start();

    std::cout << "Waiting for SDO request 0x2F 0x1000 on " << canInterface << "..." << std::endl;
    if (frameReceived.wait_for(std::chrono::seconds(30)) != std::future_status::ready) {
        std::cerr << "Expected SDO frame not received" << std::endl;
        return 1;
    }
    std::cout << "Expected SDO frame received and answered" << std::endl;
    return 0;
}
