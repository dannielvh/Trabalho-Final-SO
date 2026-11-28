#ifndef MMU_HPP
#define MMU_HPP

#include "imemory.hpp"
#include "memory_system.hpp"

#include <memory>

/**
 * Adaptador IMemory por processo.
 *
 * A CPU enxerga um espaço lógico contíguo; a MMU converte cada acesso em uma
 * tradução de página executada pelo MemorySystem compartilhado.
 */
class MMU : public IMemory {
public:
    MMU(std::shared_ptr<MemorySystem> system, int pid);

    uint16_t read(uint16_t logicalAddress, uint32_t& cycles) override;
    void write(uint16_t logicalAddress, uint16_t value, uint32_t& cycles) override;

    uint16_t read(uint16_t logicalAddress) override;
    void write(uint16_t logicalAddress, uint16_t value) override;

    int pid() const;
    const MemoryStats& getStats() const;

private:
    std::shared_ptr<MemorySystem> system_;
    int pid_;
};

#endif // MMU_HPP
