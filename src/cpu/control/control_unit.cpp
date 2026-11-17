#include "control_unit.hpp"
#include <stdexcept>
#include <string>

// ----------------------------------------------------------------------------
// Construtor e Controle Básico
// ----------------------------------------------------------------------------
ControlUnit::ControlUnit() : haltStatus(false), currentMemory(nullptr) {}

void ControlUnit::reset() {
    haltStatus = false;
}

bool ControlUnit::isHalted() const {
    return haltStatus;
}

void ControlUnit::setHalted(bool halted) {
    haltStatus = halted;
}

void ControlUnit::setMemory(IMemory* mem) {
    currentMemory = mem;
}

IMemory* ControlUnit::getMemory() const {
    return currentMemory;
}

// ----------------------------------------------------------------------------
// Etapa 1: BUSCA (Fetch)
// ----------------------------------------------------------------------------
uint16_t ControlUnit::fetch(RegisterBank &regBank, IMemory &memory, uint32_t &cycles) {
    // Lê a instrução no endereço lógico apontado pelo PC (endereço lógico puro)
    uint16_t pc = regBank.getPC();
    uint16_t IR = memory.read(pc, cycles);

    regBank.setIR(IR);
    regBank.incrementPC(); // Avança o PC para a próxima instrução lógica

    return IR;
}

uint16_t ControlUnit::fetch(RegisterBank &regBank) {
    if (currentMemory == nullptr) {
        throw std::runtime_error("ControlUnit::fetch - Nenhuma IMemory vinculada a Unidade de Controle!");
    }
    uint32_t dummy = 0;
    return fetch(regBank, *currentMemory, dummy);
}

// ----------------------------------------------------------------------------
// Etapa 2: DECODIFICAÇÃO (Decode)
// ----------------------------------------------------------------------------
InstrucaoDecodificada ControlUnit::decode(uint16_t IR) const {
    InstrucaoDecodificada instr;

    instr.opcode = (IR >> 12) & 0x000F;        // Bits [15:12] -> Código da Operação
    instr.regDest = (IR >> 8) & 0x000F;       // Bits [11:8]  -> Registrador de Destino (ou Fonte 1)
    instr.regF1 = (IR >> 4) & 0x000F;         // Bits [7:4]   -> Primeiro Registrador Fonte
    instr.regF2 = IR & 0x000F;                // Bits [3:0]   -> Segundo Registrador Fonte
    instr.endereco = IR & 0x00FF;             // Bits [7:0]   -> Endereço lógico imediato (Tipo I)
    instr.enderecoJump = IR & 0x0FFF;         // Bits [11:0]  -> Endereço lógico absoluto (JUMP)

    return instr;
}

// ----------------------------------------------------------------------------
// Despacho para a ULA (operações puramente computacionais)
// ----------------------------------------------------------------------------
void ControlUnit::dispararULA(RegisterBank &regBank, ULA &ula, uint16_t opcode,
                              uint16_t regDest, uint16_t regF1,
                              uint16_t regF2) {
    // 1. A UC lê os operandos do RegisterBank
    uint16_t val1 = regBank.read(regF1);
    uint16_t val2 = regBank.read(regF2);

    // 2. Comanda a ULA para realizar o cálculo
    if (!ula.executeOpcode(opcode, val1, val2)) {
        throw std::runtime_error(
            "ControlUnit::dispararULA - Opcode invalido ou nao computacional: " +
            std::to_string(opcode));
    }

    // 3. Grava o resultado de volta no destino
    regBank.write(regDest, static_cast<uint16_t>(ula.result));
}

// ----------------------------------------------------------------------------
// Etapa 3: EXECUÇÃO (Execute)
// ----------------------------------------------------------------------------
void ControlUnit::execute(const InstrucaoDecodificada &instr,
                          RegisterBank &regBank, ULA &ula,
                          IMemory &memory, uint32_t &cycles) {
    switch (instr.opcode) {

    // --- Transferência de Memória (Paradigma Load/Store Lógico) ---
    case OP_LOAD:
        // Memória Lógica -> Registrador (sem deslocamento físico +512)
        regBank.write(instr.regDest, memory.read(instr.endereco, cycles));
        break;

    case OP_STORE:
        // Registrador -> Memória Lógica (sem deslocamento físico +512)
        memory.write(instr.endereco, regBank.read(instr.regDest), cycles);
        break;

    // --- Aritmética e Lógica (delegadas integralmente à ULA) ---
    case OP_ADD:
    case OP_SUB:
    case OP_AND:
    case OP_OR:
        dispararULA(regBank, ula, instr.opcode, instr.regDest, instr.regF1, instr.regF2);
        break;

    // --- Controle de Fluxo (Endereçamento Lógico) ---
    case OP_BEQ:
        // Comparação via subtração na ULA
        ula.execute(SUB, regBank.read(instr.regDest), regBank.read(instr.regF1));
        if (ula.result == 0) {
            regBank.setPC(instr.endereco); // Desvio lógico direto
        }
        break;

    case OP_JUMP:
        // Salto incondicional para endereço lógico absoluto
        regBank.setPC(instr.enderecoJump);
        break;

    // --- Sistema ---
    case OP_HALT:
        haltStatus = true;
        break;

    default:
        throw std::runtime_error(
            "ControlUnit::execute - Opcode Invalido detectado: 0x" +
            std::to_string(instr.opcode));
    }
}

void ControlUnit::execute(const InstrucaoDecodificada &instr,
                          RegisterBank &regBank, ULA &ula) {
    if (currentMemory == nullptr) {
        throw std::runtime_error("ControlUnit::execute - Nenhuma IMemory vinculada a Unidade de Controle!");
    }
    uint32_t dummy = 0;
    execute(instr, regBank, ula, *currentMemory, dummy);
}

// ----------------------------------------------------------------------------
// Ciclo Completo de Instrução (Fetch -> Decode -> Execute)
// ----------------------------------------------------------------------------
uint32_t ControlUnit::step(RegisterBank &regBank, ULA &ula, IMemory &memory) {
    if (haltStatus) {
        return 0;
    }

    uint32_t cycles = 0;
    uint16_t IR = fetch(regBank, memory, cycles);
    InstrucaoDecodificada instr = decode(IR);
    execute(instr, regBank, ula, memory, cycles);

    return cycles;
}

uint32_t ControlUnit::step(RegisterBank &regBank, ULA &ula) {
    if (currentMemory == nullptr) {
        throw std::runtime_error("ControlUnit::step - Nenhuma IMemory vinculada a Unidade de Controle!");
    }
    return step(regBank, ula, *currentMemory);
}
