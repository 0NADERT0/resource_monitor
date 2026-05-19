#include "httplib.h"
#include "system_monitor.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <atomic>

std::mutex data_mutex;
std::string latest_json;
std::atomic<bool> running{true};

int main() {
    httplib::Server svr;
    SystemMonitor monitor;

    svr.set_base_dir("/home/vlad/Desktop/test2/frontend/dist");

    svr.Get("/api/stats", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(data_mutex);
        res.set_content(latest_json, "application/json");
    });

    std::thread updater([&monitor]() {
        while (running) {
            std::string fresh_data = monitor.get_stats_json();
            {
                std::lock_guard<std::mutex> lock(data_mutex);
                latest_json = fresh_data;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });

    std::cout << "Starting PC Monitor Server on http://0.0.0.0:8080" << std::endl;
    svr.listen("0.0.0.0", 8080);
    
    running = false;
    updater.join();
    return 0;
}