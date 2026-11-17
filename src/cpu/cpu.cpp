#include "cpu.hpp"
#include <iostream>

// ----------------------------------------------------------------------------
// Construtor e Inicialização
// ----------------------------------------------------------------------------
CPU::CPU() {
    reset();
}

void CPU::reset() {
    regBank.reset();
    regBank.setPC(0x0000); // Endereço lógico inicial padrão de um processo
    controlUnit.reset();
}

void CPU::setPC(uint16_t startAddress) {
    regBank.setPC(startAddress);
}

bool CPU::isHalted() const {
    return controlUnit.isHalted();
}

void CPU::setMemory(IMemory* mem) {
    controlUnit.setMemory(mem);
}

IMemory* CPU::getMemory() const {
    return controlUnit.getMemory();
}

// ----------------------------------------------------------------------------
// Execução do Ciclo de Instrução
// ----------------------------------------------------------------------------
uint32_t CPU::step(IMemory& memory) {
    return controlUnit.step(regBank, ula, memory);
}

uint32_t CPU::step() {
    return controlUnit.step(regBank, ula);
}

// ----------------------------------------------------------------------------
// Troca de Contexto de Hardware
// ----------------------------------------------------------------------------
CPUContext CPU::getContext() const {
    return regBank.getContext();
}

void CPU::setContext(const CPUContext& ctx) {
    regBank.setContext(ctx);
}

// ----------------------------------------------------------------------------
// Acessores e Impressão
// ----------------------------------------------------------------------------
RegisterBank& CPU::getRegisterBank() {
    return regBank;
}

const RegisterBank& CPU::getRegisterBank() const {
    return regBank;
}

ULA& CPU::getULA() {
    return ula;
}

const ULA& CPU::getULA() const {
    return ula;
}

ControlUnit& CPU::getControlUnit() {
    return controlUnit;
}

const ControlUnit& CPU::getControlUnit() const {
    return controlUnit;
}

void CPU::imprimirEstado(std::ostream& out) const {
    regBank.imprimirEstado(out);
}
