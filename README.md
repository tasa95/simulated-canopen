# SimulatedCanOpen

[![CI](https://github.com/tasa95/simulated-canopen/actions/workflows/ci.yml/badge.svg)](https://github.com/tasa95/simulated-canopen/actions/workflows/ci.yml)

C++17 library that simulates a **CANopen slave node** on SocketCAN (Linux). It is meant for writing
unit and end-to-end tests of a CANopen master without real hardware: the simulated node answers on a
CAN bus (real or virtual `vcan`) as a device would, and the test observes every frame it receives.

> **Status: being refactored.** The API may still change (CAN transport abstraction, configurable
> object dictionary, GoogleTest unit tests).

## Features

| Feature | CANopen | COB-ID |
|---|---|---|
| Boot-up frame at start-up | NMT error control | `0x700 + nodeID`, data `00` |
| Periodic heartbeat (current NMT state) | NMT error control | `0x700 + nodeID` |
| NMT state changes (Operational, Pre-operational, Stopped) | NMT | `0x000` |
| Initialisation SDO responses: producer heartbeat `1017h`, device type `1000h`, identity `1018h` sub-indexes 1 to 3 | SDO | request `0x600 + nodeID`, response `0x580 + nodeID` |
| Every received frame (SDO, PDO, NMT, error) forwarded to the observers | – | – |

## Requirements

- Linux with SocketCAN (`vcan` module for a virtual bus)
- CMake ≥ 3.14, a C++17 compiler (GCC or Clang), Ninja (optional)
- `can-utils` for `cansend` and `candump` (optional, handy for manual tests)

```bash
# Fedora
sudo dnf install cmake ninja-build gcc-c++ can-utils
# Debian / Ubuntu
sudo apt install cmake ninja-build g++ can-utils
```

## Building

The top-level `Makefile` drives CMake: `make help` lists every target.

```bash
make            # configure (if needed) and build into build/
make release    # build in Release mode into build-release/
make rebuild    # build from scratch
make lint       # check the naming convention (clang-tidy, see .clang-tidy)
```

Or with CMake directly:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

The build generates `build/compile_commands.json`, which clangd (VS Code) picks up automatically.

## Trying it on a virtual bus

```bash
sudo make vcan-up     # create and bring up vcan0 (must be run with sudo)
make candump          # terminal 1: display the frames on the bus
make run              # terminal 2: start the simulated node (node ID 0x10)
make send-sdo         # terminal 3: send 610#2F00100000000000
```

The node answers `590#6000100000000000` and the example exits successfully. `sudo make vcan-down`
deletes the interface. The targets that need root check the UID and stop if they are not run with
`sudo`.

## Using it in a project

### CMake integration

```cmake
add_subdirectory(SimulatedCanOpen)
target_link_libraries(my_tests PRIVATE SIMULATED_CAN_OPEN)
```

The example is only built when SimulatedCanOpen is the top-level project
(option `SIMULATED_CAN_OPEN_BUILD_EXAMPLE`).

### Observing the received frames

```cpp
#include "simulated_canopen.hpp"
#include "eframe_event.hpp"
#include "sdoframe_receivedevent.hpp"

class MyTestObserver : public ISimulatedCanOpenObserver {
public:
    void Update(std::shared_ptr<ISimulatedCanOpenEvent> event) override {
        if (event->GetType() == FrameEventToInteger(FrameEvent::kSdo)) {
            auto* sdo = dynamic_cast<SdoFrameReceivedEvent*>(event.get());
            // sdo->GetData(): the 8 bytes, sdo->GetFrameCanId(): 0x600 (request) or 0x580 (response)
        }
    }
};

auto node = std::make_shared<SimulatedCanOpen>("vcan0", 0x10);  // interface, node ID
MyTestObserver observer;
node->Attach(&observer);
node->Start();          // boot-up, then heartbeat and reading threads
// ... test scenario ...
node->Stop();
node->Detach(&observer);
```

`Update()` is called on the reading thread: protect any data shared with the test thread (see
[`example/app_example.cpp`](example/app_example.cpp), which uses a `std::mutex` and a
`std::promise` to wait for a given frame).

## Tests

| Type | Command | Description |
|---|---|---|
| End-to-end | `make e2e` | Runs the example on `vcan0`, checks the boot-up frame, sends an SDO request and checks the response ([`scripts/e2e_smoke.sh`](scripts/e2e_smoke.sh)). Requires `sudo make vcan-up`. |
| Unit | to come | GoogleTest + CTest, with an in-memory CAN transport. |

## Continuous integration

The [`.github/workflows/ci.yml`](.github/workflows/ci.yml) workflow runs on every push to `main`
and on every pull request:

- **build**: GCC and Clang, Debug and Release, with `-Wall -Wextra -Wpedantic -Werror`;
- **lint**: Google naming convention checked by clang-tidy (`make lint`, see [`.clang-tidy`](.clang-tidy));
- **e2e**: *disabled in CI for now* (commented-out job). The GitHub runner kernel has no matching
  `linux-modules-extra` package, so the `vcan` module is not available there.
  Run these tests locally with `sudo make vcan-up && make e2e`.

Every step runs in the image defined by [`docker/Dockerfile`](docker/Dockerfile)
(Ubuntu 24.04, CMake, Ninja, GCC, Clang, clang-tidy, can-utils). For the e2e tests, the `vcan` kernel
module must be loaded on the host, as a container shares the host kernel. To reproduce the CI
locally (`podman` works the same way):

```bash
docker build -t simulated-canopen-ci -f docker/Dockerfile .
docker run --rm -v "$PWD":/src -w /src simulated-canopen-ci make

# e2e: the vcan module must be loaded on the host (sudo modprobe vcan)
docker run --rm --cap-add=NET_ADMIN -v "$PWD":/src -w /src simulated-canopen-ci \
    sh -c 'make vcan-up && make e2e'
```

## Project layout

```
abstract/                    Observer / Subject / Event interfaces
events/                      events per frame type (SDO, PDO, NMT, error) and CANopen enums
simulated_canopen.*          public API of the simulated node (pimpl facade, the only header to include)
internal/                    implementation, not exposed to users:
  simulated_canopen_impl.*            CAN socket, boot-up, heartbeat, frame reading
  simulated_canopen_core_listener.*   node responses (NMT states, initialisation SDOs)
simulated_canopen_subject.*  list of observers
unique_fd.*                  RAII owner of a file descriptor (CAN socket, eventfd)
example/                     example application used by the e2e test
scripts/                     test scripts
```

## Known limitations

- Hard-coded SDO response values (vendor ID `0x12345678`, etc.).
- The target node ID of NMT commands is not checked: the node reacts to every NMT command.

## License

Distributed under the MIT License: see [`LICENSE`](LICENSE).
