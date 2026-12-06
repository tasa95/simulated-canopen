cmake_minimum_required(VERSION 3.14)
project(SIMULATED_CAN_OPEN VERSION 1.0.0 LANGUAGES CXX)

# Generate compile_commands.json for clangd / VS Code
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build the example only when this project is the top-level one
# (not when it is pulled in with add_subdirectory()).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(SIMULATED_CAN_OPEN_IS_TOP_LEVEL ON)
else()
    set(SIMULATED_CAN_OPEN_IS_TOP_LEVEL OFF)
endif()
option(SIMULATED_CAN_OPEN_BUILD_EXAMPLE "Build the example application" ${SIMULATED_CAN_OPEN_IS_TOP_LEVEL})

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------
add_library(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE
    simulated_canopen.cpp
    internal/simulated_canopen_impl.cpp
    internal/simulated_canopen_core_listener.cpp
    simulated_canopen_subject.cpp
    unique_fd.cpp
    events/nmtframe_receivedevent.cpp
    events/pdoframe_receivedevent.cpp
    events/sdoframe_receivedevent.cpp
    events/errorframe_receivedevent.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/abstract
    ${CMAKE_CURRENT_SOURCE_DIR}/events
)

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_EXTENSIONS OFF)

target_link_libraries(${PROJECT_NAME} PUBLIC Threads::Threads)

# ---------------------------------------------------------------------------
# Example
# ---------------------------------------------------------------------------
if(SIMULATED_CAN_OPEN_BUILD_EXAMPLE)
    add_executable(simulated_canopen_example
        example/main.cpp
        example/app_example.cpp
    )
    target_link_libraries(simulated_canopen_example PRIVATE ${PROJECT_NAME})
endif()
