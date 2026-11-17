#include <iostream>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include "../cpu.hpp"
#include "../../process_memory.hpp"
#include "../../defines.hpp"

#define TEST_ASSERT(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__ \
                      << " Assercao falhou: " #condition << std::endl; \
            std::exit(1); \
        } \
    } while (0)

void testCPUWithRealULA() {
    std::cout << "[TEST] Testando Integracao CPU + RegisterBank + ULA Real + IMemory...\n";

    // 1. Inicializa CPU e memória lógica
    CPU cpu;
    cpu.reset();
    ProcessMemory mem(256);
    cpu.setMemory(&mem);

    // 2. Prepara dados na memória lógica do processo
    // Endereço lógico 10: 15
    // Endereço lógico 11: 25
    mem.write(10, 15);
    mem.write(11, 25);

    // 3. Carrega programa de teste na memória a partir do endereço lógico 0x0000
    // 0: LOAD R0, [10]        (0x100A) -> R0 = 15
    // 1: LOAD R1, [11]        (0x110B) -> R1 = 25
    // 2: ADD  R2, R0, R1      (0x2201) -> R2 = 15 + 25 = 40 (via ULA)
    // 3: SUB  R3, R2, R0      (0x4320) -> R3 = 40 - 15 = 25 (via ULA)
    // 4: STORE R2, [12]       (0x320C) -> mem[12] = 40
    // 5: HALT                 (0xF000)
    std::vector<uint16_t> programa = {
        0x100A, // LOAD R0, [10]
        0x110B, // LOAD R1, [11]
        0x2201, // ADD  R2, R0, R1
        0x4320, // SUB  R3, R2, R0
        0x320C, // STORE R2, [12]
        0xF000  // HALT
    };

    for (size_t i = 0; i < programa.size(); ++i) {
        mem.write(static_cast<uint16_t>(i), programa[i]);
    }

    // 4. Executa ciclo a ciclo
    TEST_ASSERT(!cpu.isHalted());

    // Ciclo 1: LOAD R0, [10]
    uint32_t c1 = cpu.step();
    TEST_ASSERT(c1 == 2);
    TEST_ASSERT(cpu.getRegisterBank().read(0) == 15);
    TEST_ASSERT(cpu.getRegisterBank().getPC() == 1);

    // Ciclo 2: LOAD R1, [11]
    uint32_t c2 = cpu.step();
    TEST_ASSERT(c2 == 2);
    TEST_ASSERT(cpu.getRegisterBank().read(1) == 25);
    TEST_ASSERT(cpu.getRegisterBank().getPC() == 2);

    // Ciclo 3: ADD R2, R0, R1 (Calculo real da ULA)
    uint32_t c3 = cpu.step();
    TEST_ASSERT(c3 == 1);
    TEST_ASSERT(cpu.getRegisterBank().read(2) == 40);
    TEST_ASSERT(!cpu.getULA().overflow);

    // Ciclo 4: SUB R3, R2, R0 (Calculo real da ULA)
    uint32_t c4 = cpu.step();
    TEST_ASSERT(c4 == 1);
    TEST_ASSERT(cpu.getRegisterBank().read(3) == 25);
    TEST_ASSERT(!cpu.getULA().overflow);

    // Ciclo 5: STORE R2, [12]
    uint32_t c5 = cpu.step();
    TEST_ASSERT(c5 == 2);
    TEST_ASSERT(mem.read(12) == 40);

    // Ciclo 6: HALT
    uint32_t c6 = cpu.step();
    TEST_ASSERT(c6 == 1);
    TEST_ASSERT(cpu.isHalted());

    std::cout << "[PASS] Integracao CPU + RegisterBank + ULA passou com sucesso!\n";
}

int main() {
    std::cout << "==================================================\n";
    std::cout << "     SUITE DE INTEGRACAO: CPU + BANCO + ULA\n";
    std::cout << "==================================================\n\n";

    testCPUWithRealULA();

    std::cout << "\nTODOS OS TESTES DE INTEGRACAO PASSARAM COM EXCELENCIA!\n";
    return 0;
}
