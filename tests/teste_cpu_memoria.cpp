#include "../src/cpu/cpu.hpp"
#include "../src/process_memory.hpp"
#include <cassert>
#include <iostream>
#include <memory>

using namespace std;

// Monta o exemplo da sessao 4 do PDF - CICLO DE EXECUCAO
void carregarJobSoma(ProcessMemory& mem, uint16_t a, uint16_t b) {
    mem.write(0, 0x100A); // LOAD  R0, [10]
    mem.write(1, 0x110B); // LOAD  R1, [11]
    mem.write(2, 0x2201); // ADD   R2, R0, R1
    mem.write(3, 0x320C); // STORE R2, [12]
    mem.write(4, 0xF000); // HALT

    mem.write(10, a); // variavel A
    mem.write(11, b); // variavel B
    mem.write(12, 0); // variavel C (inicia em zero)
}

void testeCpuLeEEscreveNaRamCorretamente() {
    ProcessMemory mem(256);
    carregarJobSoma(mem, 5, 7);

    CPU cpu;
    cpu.setMemory(&mem);
    cpu.setPC(0);

    int passos = 0;
    while (!cpu.isHalted()) {
        cpu.step();
        passos++;
        assert(passos < 100 && "CPU nao parou - possivel loop infinito");
    }

    // CPU leu A e B, somou e escreveu C corretamente, e guardou no endereco correto
    assert(mem.read(12) == 12);
    cout << "OK: CPU calcula e grava o resultado corretamente na RAM (5+7=12)\n";
}

void testeCpuRespeitaEnderecoRelativoAoJob() {
    ProcessMemory mem(256);
    carregarJobSoma(mem, 100, 23);

    CPU cpu;
    cpu.setMemory(&mem);
    cpu.setPC(0);

    while (!cpu.isHalted()) cpu.step();

    assert(mem.read(12) == 123);
    cout << "OK: enderecamento logico funciona com outros valores de A e B\n";
}

void testeCpuNaoEscreveForaDoEsperado() {
    ProcessMemory mem(256);
    mem.write(13, 0xDEAD); // sentinela antes de rodar o job
    carregarJobSoma(mem, 1, 1);

    CPU cpu;
    cpu.setMemory(&mem);
    cpu.setPC(0);

    while (!cpu.isHalted()) cpu.step();

    assert(mem.read(12) == 2);
    assert(mem.read(13) == 0xDEAD); // sentinela intacta
    cout << "OK: STORE nao escreve fora do endereco de destino\n";
}

void testeOpcodeInvalidoLancaExcecao() {
    ProcessMemory mem(256);
    mem.write(0, 0x9000); // 0x9 opcode invalido
    mem.write(1, 0xF000); // HALT

    CPU cpu;
    cpu.setMemory(&mem);
    cpu.setPC(0);

    bool lancou = false;
    try {
        cpu.step();
    } catch (exception&) {
        lancou = true;
    }
    assert(lancou && "Opcode invalido deveria lancar excecao (para o SO poder abortar o job)");
    cout << "OK: opcode invalido lanca excecao corretamente\n";
}

int main() {
    testeCpuLeEEscreveNaRamCorretamente();
    testeCpuRespeitaEnderecoRelativoAoJob();
    testeCpuNaoEscreveForaDoEsperado();
    testeOpcodeInvalidoLancaExcecao();
    cout << "Todos os testes de integracao CPU-memoria passaram!\n";
    return 0;
}
