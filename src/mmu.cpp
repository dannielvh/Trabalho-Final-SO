#include "mmu.hpp"

#include <stdexcept>

MMU::MMU(std::shared_ptr<MemorySystem> system, int pid)
    : system_(std::move(system)), pid_(pid) {
    if (!system_) {
        throw std::invalid_argument("MMU: gerenciador de memoria nulo");
    }
}

uint16_t MMU::read(uint16_t logicalAddress, uint32_t& cycles) {
    return system_->read(pid_, logicalAddress, cycles);
}

void MMU::write(uint16_t logicalAddress, uint16_t value, uint32_t& cycles) {
    system_->write(pid_, logicalAddress, value, cycles);
}

uint16_t MMU::read(uint16_t logicalAddress) {
    uint32_t dummy = 0;
    return read(logicalAddress, dummy);
}

void MMU::write(uint16_t logicalAddress, uint16_t value) {
    uint32_t dummy = 0;
    write(logicalAddress, value, dummy);
}

int MMU::pid() const {
    return pid_;
}

const MemoryStats& MMU::getStats() const {
    return system_->getStats();
}
