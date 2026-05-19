#ifndef SYSTEM_MONITOR_H
#define SYSTEM_MONITOR_H

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

struct CpuData {
    double usage_percent;
    int core_count;
    std::vector<double> per_core_usage;
};

struct MemData {
    unsigned long total_kb;
    unsigned long used_kb;
    unsigned long free_kb;
    double usage_percent;
};

struct ProcessInfo {
    int pid;
    std::string name;
    double cpu_percent;
    unsigned long mem_kb;
};

class SystemMonitor {
public:
    SystemMonitor();
    std::string get_stats_json();

private:
    CpuData read_cpu_stats();
    MemData read_mem_stats();
    std::vector<ProcessInfo> read_process_stats();

    int num_cores;
    std::vector<unsigned long> prev_total_times;
    std::vector<unsigned long> prev_idle_times;
};

#endif