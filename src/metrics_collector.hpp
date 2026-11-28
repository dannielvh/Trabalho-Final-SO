#ifndef METRICS_COLLECTOR_HPP
#define METRICS_COLLECTOR_HPP

#include "simulator.hpp"
#include <cstdint>
#include <string>
#include <vector>

struct ProcessRunMetrics {
    int pid = 0;
    std::string job;
    int priority = 0;
    uint32_t burst = 0;
    uint32_t arrival = 0;
    uint32_t firstExecution = 0;
    uint32_t finish = 0;
    uint32_t cpuCycles = 0;
    uint32_t contextSwitches = 0;
    uint32_t turnaround = 0;
    uint32_t waiting = 0;
    uint32_t response = 0;
    uint64_t pageFaults = 0;
    uint64_t pageHits = 0;
    bool completed = false;
};

struct CoreRunMetrics {
    int coreId = 0;
    uint32_t busyCycles = 0;
    uint32_t contextSwitchCycles = 0;
    double utilization = 0.0;
    double efficiency = 0.0;
};

struct SimulationMetrics {
    uint32_t jobsTotal = 0;
    uint32_t jobsCompleted = 0;
    uint32_t totalCycles = 0;
    uint32_t cpuCycles = 0;
    uint32_t contextSwitchCycles = 0;
    uint64_t pageFaults = 0;
    uint64_t pageHits = 0;
    uint64_t pageReplacements = 0;
    double pageFaultRate = 0.0;
    double throughput = 0.0;
    double averageTurnaround = 0.0;
    double averageWaiting = 0.0;
    double averageResponse = 0.0;
    double averageCoreUtilization = 0.0;
    double averageCoreEfficiency = 0.0;
    std::vector<ProcessRunMetrics> processes;
    std::vector<CoreRunMetrics> cores;
};

/** Coleta métricas determinísticas e grava os artefatos de uma execução. */
class MetricsCollector {
public:
    static SimulationMetrics collect(const Simulator& simulator);

    static void appendCsv(const std::string& path,
                          const std::string& runId,
                          const std::string& experiment,
                          const std::string& workload,
                          const SimulatorConfig& config,
                          const SimulationMetrics& metrics,
                          const SimulationMetrics& baseline,
                          const std::string& status = "completed",
                          const std::string& notes = "");

    static void writeLog(const std::string& path,
                         const std::string& runId,
                         const std::string& experiment,
                         const std::string& workload,
                         const SimulatorConfig& config,
                         const SimulationMetrics& metrics,
                         const SimulationMetrics& baseline);

    static void writeTrace(const std::string& path, const Simulator& simulator);
};

#endif // METRICS_COLLECTOR_HPP
