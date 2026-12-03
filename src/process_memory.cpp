#include "process_memory.hpp"
#include <iomanip>
#include <sstream>

ProcessMemory::ProcessMemory(size_t logicalSize, uint32_t accessCost)
    : storage(logicalSize, 0), limit(logicalSize), ramAccessCost(accessCost) {}

uint16_t ProcessMemory::read(uint16_t logicalAddress, uint32_t &cycles) {
    if (logicalAddress >= limit) {
        std::ostringstream oss;
        oss << "SEGFAULT: Acesso a endereco logico invalido: 0x"
            << std::hex << std::uppercase << logicalAddress << " (limite: 0x" << limit << ")";
        throw std::runtime_error(oss.str());
    }
    cycles += ramAccessCost;
    return storage[logicalAddress];
}

void ProcessMemory::write(uint16_t logicalAddress, uint16_t value, uint32_t &cycles) {
    if (logicalAddress >= limit) {
        std::ostringstream oss;
        oss << "SEGFAULT: Tentativa de escrita em endereco logico invalido: 0x"
            << std::hex << std::uppercase << logicalAddress << " (limite: 0x" << limit << ")";
        throw std::runtime_error(oss.str());
    }
    cycles += ramAccessCost;
    storage[logicalAddress] = value;
}

uint16_t ProcessMemory::read(uint16_t logicalAddress) {
    uint32_t dummy = 0;
    return read(logicalAddress, dummy);
}

void ProcessMemory::write(uint16_t logicalAddress, uint16_t value) {
    uint32_t dummy = 0;
    write(logicalAddress, value, dummy);
}

void ProcessMemory::loadProgram(const std::vector<uint16_t>& instrucoes,
                               const std::vector<std::pair<uint16_t, uint16_t>>& variaveis) {
    for (size_t i = 0; i < instrucoes.size(); ++i) {
        if (i >= limit) {
            throw std::runtime_error("ProcessMemory::loadProgram - Codigo excede limite logico do processo");
        }
        storage[i] = instrucoes[i];
    }

    for (const auto& var : variaveis) {
        uint16_t endereco = var.first;
        uint16_t valor = var.second;
        if (endereco >= limit) {
            throw std::runtime_error("ProcessMemory::loadProgram - Variavel excede limite logico do processo");
        }
        storage[endereco] = valor;
    }
}

void ProcessMemory::reset() {
    std::fill(storage.begin(), storage.end(), 0);
}

size_t ProcessMemory::size() const {
    return limit;
}

const std::vector<uint16_t>& ProcessMemory::getStorage() const {
    return storage;
}

uint16_t ProcessMemory::rawRead(size_t index) const {
    if (index >= limit) {
        throw std::out_of_range("ProcessMemory::rawRead - indice fora do limite logico");
    }
    return storage[index];
}

void ProcessMemory::rawWrite(size_t index, uint16_t value) {
    if (index >= limit) {
        throw std::out_of_range("ProcessMemory::rawWrite - indice fora do limite logico");
    }
    storage[index] = value;
}

