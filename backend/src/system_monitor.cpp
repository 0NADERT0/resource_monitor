#include "system_monitor.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <unistd.h>
#include <iostream>

SystemMonitor::SystemMonitor() : num_cores(sysconf(_SC_NPROCESSORS_ONLN)) {
    int size = num_cores + 1;
    prev_total_times.resize(size, 0);
    prev_idle_times.resize(size, 0);
}

std::string SystemMonitor::get_stats_json() {
    auto cpu = read_cpu_stats();
    auto mem = read_mem_stats();
    auto procs = read_process_stats();

    nlohmann::json j;

    j["cpu"]["total"] = cpu.usage_percent;
    j["cpu"]["cores"] = cpu.core_count;
    j["cpu"]["per_core"] = cpu.per_core_usage;

    j["mem"]["total"] = mem.total_kb;
    j["mem"]["used"] = mem.used_kb;
    j["mem"]["free"] = mem.free_kb;
    j["mem"]["percent"] = mem.usage_percent;


    j["processes"] = nlohmann::json::array();
    std::sort(procs.begin(), procs.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
        return a.cpu_percent > b.cpu_percent;
    });

    size_t limit = std::min(procs.size(), static_cast<size_t>(5));
    for (size_t i = 0; i < limit; ++i) {
        j["processes"].push_back({
            {"pid", procs[i].pid},
            {"name", procs[i].name},
            {"cpu", procs[i].cpu_percent},
            {"mem", procs[i].mem_kb}
        });
    }

    return j.dump();
}

CpuData SystemMonitor::read_cpu_stats() {
    CpuData data;
    data.core_count = num_cores;
    data.per_core_usage.resize(num_cores, 0.0);

    std::ifstream stat_file("/proc/stat");
    if (!stat_file.is_open()) return data;

    std::string line;
    int core_idx = 0;

    while (std::getline(stat_file, line)) {
        if (line.rfind("cpu", 0) == 0) {
            std::istringstream iss(line);
            std::string label;
            iss >> label;

            unsigned long user, nice, system, idle, iowait, irq, softirq, steal;
            iss >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

            unsigned long total = user + nice + system + idle + iowait + irq + softirq + steal;
            unsigned long idle_time = idle + iowait;

            if (prev_total_times[core_idx] > 0 && total > prev_total_times[core_idx]) {
                unsigned long diff_total = total - prev_total_times[core_idx];
                unsigned long diff_idle = idle_time - prev_idle_times[core_idx];
                double usage = (1.0 - static_cast<double>(diff_idle) / diff_total) * 100.0;

                if (core_idx == 0) {
                    data.usage_percent = usage;
                } else {
                    data.per_core_usage[core_idx - 1] = usage;
                }
            }

            prev_total_times[core_idx] = total;
            prev_idle_times[core_idx] = idle_time;
            core_idx++;
        }
    }
    return data;
}

MemData SystemMonitor::read_mem_stats() {
    MemData data{};
    unsigned long mem_free = 0, buffers = 0, cached = 0, s_reclaimable = 0;

    std::ifstream meminfo("/proc/meminfo");
    std::string line;
    while (std::getline(meminfo, line)) {
        std::istringstream iss(line);
        std::string key;
        unsigned long value;
        std::string unit;
        iss >> key >> value >> unit;

        if (key == "MemTotal:") data.total_kb = value;
        else if (key == "MemFree:") mem_free = value;
        else if (key == "Buffers:") buffers = value;
        else if (key == "Cached:") cached = value;
        else if (key == "SReclaimable:") s_reclaimable = value;
    }

    unsigned long truly_free = mem_free + buffers + cached + s_reclaimable;
    
 
    data.free_kb = std::max(truly_free, data.free_kb); 
    
    data.used_kb = data.total_kb - data.free_kb;
    if (data.total_kb > 0) {
        data.usage_percent = (static_cast<double>(data.used_kb) / data.total_kb) * 100.0;
    }
    
    data.usage_percent = std::clamp(data.usage_percent, 0.0, 100.0);
    
    return data;
}

std::vector<ProcessInfo> SystemMonitor::read_process_stats() {
    std::vector<ProcessInfo> processes;
    FILE* pipe = popen("ps -eo pid,comm,%cpu,rss --sort=-%cpu --no-headers | head -n 10", "r");
    if (!pipe) return processes;

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        ProcessInfo p;
        std::istringstream iss(buffer);
        iss >> p.pid >> p.name >> p.cpu_percent >> p.mem_kb;
        processes.push_back(p);
    }
    pclose(pipe);
    return processes;
}