cmake_minimum_required(VERSION 3.14)
project(pc_monitor_backend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 1. Загрузка nlohmann/json
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

include_directories(include)

# 2. Поиск OpenSSL для WebSocket
find_package(OpenSSL REQUIRED)

# 3. Создание исполняемого файла (ТОЛЬКО ОДИН РАЗ)
add_executable(monitor_server
    src/main.cpp
    src/system_monitor.cpp
)

# 4. Линковка библиотек
target_link_libraries(monitor_server PRIVATE 
    pthread 
    OpenSSL::SSL 
    OpenSSL::Crypto 
    nlohmann_json::nlohmann_json
)

# 5. Включение поддержки WebSocket на уровне компилятора
#target_compile_definitions(monitor_server PRIVATE CPPHTTPLIB_USE_WEBSOCKET)