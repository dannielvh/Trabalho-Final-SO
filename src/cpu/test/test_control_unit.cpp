#include "../control/control_unit.hpp"
#include "../registers/register_bank.hpp"
#include "../ula/ula.hpp"
#include "../../defines.hpp"
#include "../../process_memory.hpp"
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#define TEST_ASSERT(condition)                                                 \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__                   \
                << " Assercao falhou: " #condition << std::endl;               \
      std::exit(1);                                                            \
    }                                                                          \
  } while (0)

// Teste 1: Decodificação pura (mascaramento de bits), isolada do resto da CPU
void testDecode() {
  std::cout << "[TEST] Testando Decodificacao (mascaramento de bits)...\n";
  ControlUnit uc;

  // Exemplo: 0x124F -> LOAD R2, [0x4F]
  InstrucaoDecodificada instr = uc.decode(0x124F);
  TEST_ASSERT(instr.opcode == 0x1);
  TEST_ASSERT(instr.regDest == 0x2);
  TEST_ASSERT(instr.endereco == 0x4F);

  // ADD R2, R0, R1 (0x2201)
  InstrucaoDecodificada add = uc.decode(0x2201);
  TEST_ASSERT(add.opcode == OP_ADD);
  TEST_ASSERT(add.regDest == 2);
  TEST_ASSERT(add.regF1 == 0);
  TEST_ASSERT(add.regF2 == 1);

  // JUMP para endereco absoluto 0x0A0 (0x80A0 -> opcode 8, resto 0x0A0)
  InstrucaoDecodificada jmp = uc.decode(0x80A0);
  TEST_ASSERT(jmp.opcode == OP_JUMP);
  TEST_ASSERT(jmp.enderecoJump == 0x0A0);

  std::cout << "[PASS] Decodificacao validada!\n";
}

// Teste 2: Fetch isolado sobre IMemory (busca + atualizacao de PC/IR)
void testFetch() {
  std::cout << "[TEST] Testando Busca (Fetch) via IMemory e atualizacao de PC/IR...\n";
  ControlUnit uc;
  RegisterBank regBank;
  ProcessMemory mem(256);

  regBank.reset();
  regBank.setPC(0x0000);
  uc.reset();

  mem.write(0x0000, 0xF000); // HALT no endereco logico 0

  uint32_t cycles = 0;
  uint16_t IR = uc.fetch(regBank, mem, cycles);

  TEST_ASSERT(IR == 0xF000);
  TEST_ASSERT(regBank.getIR() == 0xF000);
  TEST_ASSERT(regBank.getPC() == 0x0001); // PC logico incrementado
  TEST_ASSERT(cycles == 1);               // 1 ciclo de leitura da memoria

  std::cout << "[PASS] Busca validada!\n";
}

// Teste 3: Ciclo completo C = A + B com endereçamento lógico puro e verificação de custo
void testCicloCompletoSoma() {
  std::cout << "[TEST] Testando Ciclo Completo Refatorado (Fetch-Decode-Execute) e Custo de Ciclos...\n";
  ControlUnit uc;
  RegisterBank regBank;
  ULA ula;
  ProcessMemory mem(256);

  regBank.reset();
  regBank.setPC(0x0000);
  uc.reset();
  uc.setMemory(&mem);

  // Programa em endereços lógicos diretos (sem +512!):
  // 0: LOAD R0, [10] (0x100A)
  // 1: LOAD R1, [11] (0x110B)
  // 2: ADD  R2, R0, R1 (0x2201)
  // 3: STORE R2, [12] (0x320C)
  // 4: HALT (0xF000)
  mem.write(0, 0x100A);
  mem.write(1, 0x110B);
  mem.write(2, 0x2201);
  mem.write(3, 0x320C);
  mem.write(4, 0xF000);

  mem.write(10, 5); // A = 5
  mem.write(11, 7); // B = 7
  mem.write(12, 0); // C = 0

  TEST_ASSERT(!uc.isHalted());

  // LOAD R0, [10] -> custo esperado = 2 ciclos (fetch + read)
  uint32_t c1 = uc.step(regBank, ula, mem);
  TEST_ASSERT(c1 == 2);
  TEST_ASSERT(regBank.read(0) == 5);

  // LOAD R1, [11] -> custo esperado = 2 ciclos (fetch + read)
  uint32_t c2 = uc.step(regBank, ula, mem);
  TEST_ASSERT(c2 == 2);
  TEST_ASSERT(regBank.read(1) == 7);

  // ADD R2, R0, R1 -> custo esperado = 1 ciclo (fetch)
  uint32_t c3 = uc.step(regBank, ula, mem);
  TEST_ASSERT(c3 == 1);
  TEST_ASSERT(regBank.read(2) == 12);
  TEST_ASSERT(!ula.overflow);

  // STORE R2, [12] -> custo esperado = 2 ciclos (fetch + write)
  uint32_t c4 = uc.step(regBank, ula, mem);
  TEST_ASSERT(c4 == 2);
  TEST_ASSERT(mem.read(12) == 12);

  // HALT -> custo esperado = 1 ciclo (fetch)
  uint32_t c5 = uc.step(regBank, ula, mem);
  TEST_ASSERT(c5 == 1);
  TEST_ASSERT(uc.isHalted());

  // Total de ciclos = 2 + 2 + 1 + 2 + 1 = 8 ciclos úteis
  uint32_t totalCiclos = c1 + c2 + c3 + c4 + c5;
  TEST_ASSERT(totalCiclos == 8);

  // Depois do HALT, step devolve 0 e nao tem efeito
  uint16_t pcFinal = regBank.getPC();
  uint32_t cExtra = uc.step(regBank, ula, mem);
  TEST_ASSERT(cExtra == 0);
  TEST_ASSERT(regBank.getPC() == pcFinal);

  std::cout << "[PASS] Ciclo completo de soma validado com sucesso!\n";
}

// Teste 4: Controle de fluxo - BEQ e JUMP em endereçamento lógico
void testControleDeFluxo() {
  std::cout << "[TEST] Testando Controle de Fluxo Logico (BEQ / JUMP sem +512)...\n";
  ControlUnit uc;
  RegisterBank regBank;
  ULA ula;
  ProcessMemory mem(256);

  regBank.reset();
  regBank.setPC(0x0000);
  uc.reset();

  // BEQ R0, R1, [20] -> opcode 7, regDest=0, regF1=1, endereco=0x14 (20)
  // R0 == R1 == 0 -> desvio tomado para endereco logico 20 (sem +512!)
  mem.write(0, 0x7014);
  uc.step(regBank, ula, mem);
  TEST_ASSERT(regBank.getPC() == 20);

  // JUMP incondicional para endereco logico 0x0FF
  mem.write(20, 0x80FF);
  uc.step(regBank, ula, mem);
  TEST_ASSERT(regBank.getPC() == 0x0FF);

  std::cout << "[PASS] Controle de fluxo logico validado!\n";
}

// Teste 5: Opcode invalido deve lancar excecao
void testOpcodeInvalido() {
  std::cout << "[TEST] Testando deteccao de Opcode Invalido...\n";
  ControlUnit uc;
  RegisterBank regBank;
  ULA ula;
  ProcessMemory mem(256);

  regBank.reset();
  regBank.setPC(0x0000);
  uc.reset();

  // 0x9000 -> opcode 0x9 nao mapeado
  mem.write(0, 0x9000);

  bool lancou = false;
  try {
    uc.step(regBank, ula, mem);
  } catch (const std::runtime_error &) {
    lancou = true;
  }
  TEST_ASSERT(lancou);

  std::cout << "[PASS] Deteccao de opcode invalido validada!\n";
}

int main() {
  std::cout << "==================================================\n";
  std::cout << "     TESTES DA UNIDADE DE CONTROLE REFATORADA (A)\n";
  std::cout << "==================================================\n\n";

  testDecode();
  testFetch();
  testCicloCompletoSoma();
  testControleDeFluxo();
  testOpcodeInvalido();

  std::cout
      << "\nTODOS OS TESTES DA UNIDADE DE CONTROLE PASSARAM COM SUCESSO!\n";
  return 0;
}
