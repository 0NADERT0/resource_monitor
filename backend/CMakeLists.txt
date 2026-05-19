cmake_minimum_required(VERSION 3.14)
project(pc_monitor_backend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

include_directories(include)


add_executable(monitor_server
    src/main.cpp
    src/system_monitor.cpp
)

target_link_libraries(monitor_server PRIVATE 
    pthread
    nlohmann_json::nlohmann_json
)
