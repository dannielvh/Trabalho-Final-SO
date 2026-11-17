#include "../src/core.hpp"
#include "../src/process_memory.hpp"
#include "../src/defines.hpp"
#include <iostream>
#include <cassert>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__ << " - " << msg << std::endl; \
            std::exit(1); \
        } \
    } while(0)

void testInicializacaoCore() {
    std::cout << "[TEST] testInicializacaoCore..." << std::endl;
    Core core(0);
    TEST_ASSERT(core.getId() == 0, "ID do core deve ser 0");
    TEST_ASSERT(core.getRelogioLocal() == 0, "Relogio local deve iniciar em 0");
    TEST_ASSERT(core.isIdle(), "Core deve iniciar ocioso");
    TEST_ASSERT(core.getCiclosOcupados() == 0, "Ciclos ocupados deve iniciar em 0");
    TEST_ASSERT(core.getCiclosTroca() == 0, "Ciclos de troca deve iniciar em 0");
    TEST_ASSERT(core.getInstrucoes() == 0, "Instrucoes deve iniciar em 0");
    std::cout << "[PASS] testInicializacaoCore OK" << std::endl;
}

void testLoadUnloadContexto() {
    std::cout << "[TEST] testLoadUnloadContexto..." << std::endl;
    Core core(1);

    auto pcb = std::make_shared<PCB>(101, "job_teste");
    pcb->contexto.PC = 0x0004;
    pcb->contexto.R[0] = 42;
    pcb->contexto.R[3] = 99;

    core.load(pcb, 10);

    TEST_ASSERT(!core.isIdle(), "Core nao deve estar ocioso apos load");
    TEST_ASSERT(pcb->estado == ProcessState::EXECUTANDO, "Estado do PCB deve ser EXECUTANDO");
    TEST_ASSERT(core.getCPU().getRegisterBank().getPC() == 0x0004, "PC da CPU deve ser restaurado");
    TEST_ASSERT(core.getCPU().getRegisterBank().read(0) == 42, "R0 da CPU deve ser restaurado");
    TEST_ASSERT(core.getCPU().getRegisterBank().read(3) == 99, "R3 da CPU deve ser restaurado");

    // Modifica registradores da CPU em execucao
    core.getCPU().getRegisterBank().write(0, 100);
    core.getCPU().getRegisterBank().setPC(0x0005);

    auto descarregado = core.unload();
    TEST_ASSERT(core.isIdle(), "Core deve voltar a ficar ocioso apos unload");
    TEST_ASSERT(descarregado == pcb, "Unload deve retornar o mesmo PCB");
    TEST_ASSERT(pcb->estado == ProcessState::PRONTO, "PCB sem HALT deve voltar para PRONTO");
    TEST_ASSERT(pcb->contexto.PC == 0x0005, "PC salvo no PCB deve ser 0x0005");
    TEST_ASSERT(pcb->contexto.R[0] == 100, "R0 salvo no PCB deve ser 100");
    std::cout << "[PASS] testLoadUnloadContexto OK" << std::endl;
}

void testExecucaoStepECiclos() {
    std::cout << "[TEST] testExecucaoStepECiclos..." << std::endl;
    Core core(0);

    auto pcb = std::make_shared<PCB>(1, "soma");
    auto mem = std::make_shared<ProcessMemory>(256);

    // Instrucoes do programa:
    // 0: LOAD R0, [0x0A] (0x100A)
    // 1: HALT (0xF000)
    // Data:
    // 0x0A: 55 (0x0037)
    mem->loadProgram({0x100A, 0xF000}, {{0x0A, 55}});
    pcb->memoria = mem;

    core.load(pcb, 0);

    // Passo 1: LOAD R0, [0x0A]
    // Custo esperado: 1 ciclo fetch + 1 ciclo leitura RAM = 2 ciclos
    uint32_t cost1 = core.step();
    TEST_ASSERT(cost1 == 2, "LOAD deve custar 2 ciclos (fetch + read)");
    TEST_ASSERT(core.getRelogioLocal() == 2, "Relogio local deve ser 2");
    TEST_ASSERT(core.getCiclosOcupados() == 2, "Ciclos ocupados deve ser 2");
    TEST_ASSERT(core.getInstrucoes() == 1, "1 instrucao executada");
    TEST_ASSERT(pcb->tempoCPU == 2, "tempoCPU do PCB deve ser 2");
    TEST_ASSERT(core.getCPU().getRegisterBank().read(0) == 55, "R0 deve conter 55");
    TEST_ASSERT(!core.isHalted(), "Nao deve estar em HALT ainda");

    // Passo 2: HALT
    // Custo esperado: 1 ciclo fetch = 1 ciclo
    uint32_t cost2 = core.step();
    TEST_ASSERT(cost2 == 1, "HALT deve custar 1 ciclo (fetch)");
    TEST_ASSERT(core.getRelogioLocal() == 3, "Relogio local deve ser 3");
    TEST_ASSERT(core.getCiclosOcupados() == 3, "Ciclos ocupados deve ser 3");
    TEST_ASSERT(core.getInstrucoes() == 2, "2 instrucoes executadas");
    TEST_ASSERT(pcb->tempoCPU == 3, "tempoCPU do PCB deve ser 3");
    TEST_ASSERT(core.isHalted(), "Core deve indicar HALT");
    TEST_ASSERT(pcb->halted, "PCB deve indicar HALT");
    TEST_ASSERT(pcb->estado == ProcessState::TERMINADO, "Estado deve ser TERMINADO");
    TEST_ASSERT(pcb->instanteTermino == 3, "Instante de termino deve ser 3");

    std::cout << "[PASS] testExecucaoStepECiclos OK" << std::endl;
}

void testRegraTrocaContextoCusto() {
    std::cout << "[TEST] testRegraTrocaContextoCusto (cobrar ctxCost apenas se mudar processo)..." << std::endl;
    Core core(0);
    uint32_t ctxCost = 15;

    auto pcb1 = std::make_shared<PCB>(1, "job1");
    auto pcb2 = std::make_shared<PCB>(2, "job2");

    // Primeira carga no core (Job 1)
    core.load(pcb1, ctxCost);
    TEST_ASSERT(core.getCiclosTroca() == 0, "Primeira carga nao deve cobrar troca");
    TEST_ASSERT(core.getRelogioLocal() == 0, "Relogio nao deve ser incrementado");
    TEST_ASSERT(pcb1->numTrocas == 0, "Num trocas do pcb1 deve ser 0");

    core.unload();

    // Troca para processo DIFERENTE (Job 2): deve cobrar ctxCost!
    core.load(pcb2, ctxCost);
    TEST_ASSERT(core.getCiclosTroca() == ctxCost, "Troca de PID deve cobrar ctxCost");
    TEST_ASSERT(core.getRelogioLocal() == ctxCost, "Relogio deve avancar ctxCost");
    TEST_ASSERT(pcb2->numTrocas == 1, "Num trocas do pcb2 deve ser 1");

    core.unload();

    // Recarrega o MESMO processo (Job 2): NAO deve cobrar ctxCost!
    core.load(pcb2, ctxCost);
    TEST_ASSERT(core.getCiclosTroca() == ctxCost, "Recarregar o mesmo processo NAO deve cobrar ctxCost adicional");
    TEST_ASSERT(core.getRelogioLocal() == ctxCost, "Relogio NAO deve avancar");
    TEST_ASSERT(pcb2->numTrocas == 1, "Num trocas deve permanecer 1");

    core.unload();

    // Troca de volta para Job 1 (PID diferente): deve cobrar ctxCost novamente!
    core.load(pcb1, ctxCost);
    TEST_ASSERT(core.getCiclosTroca() == 2 * ctxCost, "Nova troca de PID deve cobrar ctxCost");
    TEST_ASSERT(core.getRelogioLocal() == 2 * ctxCost, "Relogio deve avancar mais ctxCost");
    TEST_ASSERT(pcb1->numTrocas == 1, "Num trocas do pcb1 agora deve ser 1");

    std::cout << "[PASS] testRegraTrocaContextoCusto OK" << std::endl;
}

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "        SUITE DE TESTES: MODULO CORE (A)         " << std::endl;
    std::cout << "==================================================" << std::endl;

    testInicializacaoCore();
    testLoadUnloadContexto();
    testExecucaoStepECiclos();
    testRegraTrocaContextoCusto();

    std::cout << "\nTODOS OS TESTES DO CORE PASSARAM COM SUCESSO!" << std::endl;
    return 0;
}

