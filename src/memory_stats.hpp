#ifndef MEMORY_STATS_HPP
#define MEMORY_STATS_HPP

#include <cstdint>
#include <unordered_map>

struct ProcessMemoryStats {
    uint64_t faults = 0;
    uint64_t hits = 0;
    uint64_t replacements = 0;
};

struct MemoryStats {
    uint64_t faults = 0;
    uint64_t hits = 0;
    uint64_t replacements = 0;
    std::unordered_map<int, ProcessMemoryStats> perProcess;

    double faultRate() const {
        const uint64_t total = faults + hits;
        return total == 0 ? 0.0 : static_cast<double>(faults) / static_cast<double>(total);
    }

    void reset() {
        faults = 0;
        hits = 0;
        replacements = 0;
        perProcess.clear();
    }
};

#endif // MEMORY_STATS_HPP
