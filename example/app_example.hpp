#ifndef APP_EXAMPLE_HPP
#define APP_EXAMPLE_HPP
/*****************************************************************************/
/*                     L I B R A R Y     I N C L U D E S                     */
/*****************************************************************************/
#include <cstdint>
#include <future>
#include <memory>
#include <mutex>
#include <vector>
/*****************************************************************************/
/*                     P R O J E C T      I N C L U D E S                    */
/*****************************************************************************/
#include "simulated_canopen.hpp"

/*****************************************************************************/
/*                     S T R U C T U R E S                                   */
/*****************************************************************************/
/**
 * @brief A frame expected by the test and the response the simulated node
 *        must send back when it receives it.
 */
struct FrameTest{
    std::shared_ptr<ISimulatedCanOpenEvent> event;  // expected frame
    std::promise<bool> frame_promise;               // fulfilled when the frame is received
    std::vector<uint8_t> response;                  // response sent back by the simulated node
    bool received = false;
};

/*****************************************************************************/
/*                    C O N S T A N T S   A N D   M A C R O S                */
/*****************************************************************************/
constexpr const char* kCanIface = "vcan0";
constexpr uint8_t kNodeId = 0x10;

/*****************************************************************************/
/*                 C L A S S    D E F I N I T I O N                          */
/*****************************************************************************/

class AppExample : public ISimulatedCanOpenObserver {
    public:
        explicit AppExample(const char* can_interface = kCanIface, uint8_t node_id = kNodeId);
        ~AppExample();

        void StartCanOpenSimulator();
        void AttachCanOpenSimulatorSubscriber(std::shared_ptr<ISimulatedCanOpenObserver> observer);

        void Start();
        void Close();
        void WaitUntilSimulatedCanOpenIsRunning();
        void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) override;
        void AddTestFrame(std::shared_ptr<FrameTest> frame_test);
        std::vector<std::shared_ptr<FrameTest>> GetFrameTests();

    private:
        std::shared_ptr<SimulatedCanOpen> simulated_can_open_;
        std::vector<std::shared_ptr<FrameTest>> frame_tests_;
        std::mutex frame_tests_mutex_;  // Update() runs on the reading thread
};

#endif  // APP_EXAMPLE_HPP
