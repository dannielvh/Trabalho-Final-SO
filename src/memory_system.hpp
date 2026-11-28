#ifndef MEMORY_SYSTEM_HPP
#define MEMORY_SYSTEM_HPP

#include "memory_stats.hpp"
#include "pcb.hpp"
#include "physical_memory.hpp"
#include "process_memory.hpp"
#include "replacement_policy.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * Gerenciador de memória virtual paginada.
 *
 * Responsabilidades:
 * - Manter a memória física compartilhada (quadros).
 * - Traduzir endereços lógicos por meio da tabela de páginas de cada PCB.
 * - Tratar faltas de página (custo fixo de 50 ciclos) e substituição FIFO/LRU.
 * - Manter o backing store lógico de cada processo (ProcessMemory).
 */
class MemorySystem {
public:
    static constexpr uint32_t PAGE_FAULT_COST = 50;
    static constexpr uint32_t RAM_ACCESS_COST = 1;

    MemorySystem(size_t frames, size_t pageSize, const std::string& policyName);

    void registerProcess(int pid, PageTable* table,
                         std::shared_ptr<ProcessMemory> backing);

    uint16_t read(int pid, uint16_t logicalAddress, uint32_t& cycles);
    void write(int pid, uint16_t logicalAddress, uint16_t value, uint32_t& cycles);

    const MemoryStats& getStats() const;
    void resetStats();

    size_t pageSize() const;
    size_t frames() const;
    std::string replacementName() const;

private:
    struct FrameOwner {
        int pid = -1;
        int page = -1;
        bool valid = false;
    };

    struct ProcessEntry {
        PageTable* table = nullptr;
        std::shared_ptr<ProcessMemory> backing;
    };

    size_t pageSize_;
    PhysicalMemory physical_;
    std::unique_ptr<ReplacementPolicy> policy_;
    std::vector<FrameOwner> frameOwners_;
    std::unordered_map<int, ProcessEntry> processes_;
    MemoryStats stats_;

    ProcessEntry& entryFor(int pid);
    void loadPage(int pid, int page, uint32_t& cycles);
};

#endif // MEMORY_SYSTEM_HPP
