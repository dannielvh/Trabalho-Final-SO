#include "../src/simulator.hpp"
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

void testSalvarRestaurarContextoCPU() {
    std::cout << "[TEST] testSalvarRestaurarContextoCPU..." << std::endl;
    CPU cpu1;
    CPU cpu2;

    cpu1.setPC(0x0020);
    cpu1.getRegisterBank().write(0, 10);
    cpu1.getRegisterBank().write(1, 20);
    cpu1.getRegisterBank().write(2, 30);
    cpu1.getRegisterBank().write(7, 70);

    // Salva o contexto de cpu1
    CPUContext ctx = cpu1.getContext();
    TEST_ASSERT(ctx.PC == 0x0020, "PC no CPUContext deve ser 0x0020");
    TEST_ASSERT(ctx.R[0] == 10, "R0 deve ser 10");
    TEST_ASSERT(ctx.R[1] == 20, "R1 deve ser 20");
    TEST_ASSERT(ctx.R[2] == 30, "R2 deve ser 30");
    TEST_ASSERT(ctx.R[7] == 70, "R7 deve ser 70");

    // Restaura o contexto em cpu2
    cpu2.setContext(ctx);
    TEST_ASSERT(cpu2.getRegisterBank().getPC() == 0x0020, "cpu2 deve ter PC 0x0020");
    TEST_ASSERT(cpu2.getRegisterBank().read(0) == 10, "cpu2 deve ter R0 = 10");
    TEST_ASSERT(cpu2.getRegisterBank().read(1) == 20, "cpu2 deve ter R1 = 20");
    TEST_ASSERT(cpu2.getRegisterBank().read(2) == 30, "cpu2 deve ter R2 = 30");
    TEST_ASSERT(cpu2.getRegisterBank().read(7) == 70, "cpu2 deve ter R7 = 70");

    std::cout << "[PASS] testSalvarRestaurarContextoCPU OK" << std::endl;
}

void testPreempcaoQuantumRoundRobin() {
    std::cout << "[TEST] testPreempcaoQuantumRoundRobin (alternancia de processos)..." << std::endl;

    // Configura simulador 1 nucleo com Round Robin e quantum de 3 ciclos
    SimulatorConfig cfg;
    cfg.numCores = 1;
    cfg.policy = SchedPolicy::RR;
    cfg.preemptive = true;
    cfg.quantum = 3;
    cfg.ctxCost = 0;

    Simulator sim(cfg);

    // Job 1: Realiza duas somas e HALT
    // 0: LOAD R0, [0x0A] (2 ciclos)
    // 1: LOAD R1, [0x0B] (2 ciclos) -> aqui quantum (3) expira apos esta instrucao!
    // 2: ADD R2, R0, R1  (1 ciclo)
    // 3: STORE R2, [0x0C](2 ciclos)
    // 4: HALT            (1 ciclo)
    auto pcb1 = std::make_shared<PCB>(1, "job1");
    auto mem1 = std::make_shared<ProcessMemory>(256);
    mem1->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 10}, {0x0B, 20}, {0x0C, 0}});
    pcb1->memoria = mem1;
    pcb1->instanteChegada = 0;

    // Job 2: Realiza soma simples e HALT
    // 0: LOAD R0, [0x0A] (2 ciclos)
    // 1: LOAD R1, [0x0B] (2 ciclos)
    // 2: ADD R2, R0, R1  (1 ciclo)
    // 3: STORE R2, [0x0C](2 ciclos)
    // 4: HALT            (1 ciclo)
    auto pcb2 = std::make_shared<PCB>(2, "job2");
    auto mem2 = std::make_shared<ProcessMemory>(256);
    mem2->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 100}, {0x0B, 200}, {0x0C, 0}});
    pcb2->memoria = mem2;
    pcb2->instanteChegada = 0;

    sim.addProcess(pcb1);
    sim.addProcess(pcb2);

    sim.run();

    // Validar que ambos terminaram com sucesso
    TEST_ASSERT(pcb1->estado == ProcessState::TERMINADO, "Job 1 deve ter terminado");
    TEST_ASSERT(pcb2->estado == ProcessState::TERMINADO, "Job 2 deve ter terminado");

    // Validar resultados dos calculos na memoria
    TEST_ASSERT(mem1->read(0x0C) == 30, "Resultado do Job 1 deve ser 10 + 20 = 30");
    TEST_ASSERT(mem2->read(0x0C) == 300, "Resultado do Job 2 deve ser 100 + 200 = 300");

    // Ambos devem ter sofrido trocas de contexto no Round Robin com quantum=3
    TEST_ASSERT(pcb1->tempoCPU == 8, "Tempo de CPU do Job 1 deve ser 8 ciclos");
    TEST_ASSERT(pcb2->tempoCPU == 8, "Tempo de CPU do Job 2 deve ser 8 ciclos");

    std::cout << "[PASS] testPreempcaoQuantumRoundRobin OK" << std::endl;
}

void testPreempcaoComCustoContexto() {
    std::cout << "[TEST] testPreempcaoComCustoContexto (-ctx-cost)..." << std::endl;

    uint32_t custoTroca = 6;
    SimulatorConfig cfg;
    cfg.numCores = 1;
    cfg.policy = SchedPolicy::RR;
    cfg.preemptive = true;
    cfg.quantum = 3;
    cfg.ctxCost = custoTroca;

    Simulator sim(cfg);

    auto pcb1 = std::make_shared<PCB>(1, "job1");
    auto mem1 = std::make_shared<ProcessMemory>(256);
    mem1->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 1}, {0x0B, 2}, {0x0C, 0}});
    pcb1->memoria = mem1;

    auto pcb2 = std::make_shared<PCB>(2, "job2");
    auto mem2 = std::make_shared<ProcessMemory>(256);
    mem2->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 5}, {0x0B, 5}, {0x0C, 0}});
    pcb2->memoria = mem2;

    sim.addProcess(pcb1);
    sim.addProcess(pcb2);

    sim.run();

    TEST_ASSERT(pcb1->estado == ProcessState::TERMINADO, "Job 1 finalizou");
    TEST_ASSERT(pcb2->estado == ProcessState::TERMINADO, "Job 2 finalizou");
    TEST_ASSERT(mem1->read(0x0C) == 3, "Memoria Job 1 correta");
    TEST_ASSERT(mem2->read(0x0C) == 10, "Memoria Job 2 correta");

    // O simulador deve ter registrado ciclos de troca de contexto maiores que zero
    TEST_ASSERT(sim.getTotalCiclosTroca() > 0, "Ciclos de troca de contexto devem ser > 0");
    TEST_ASSERT(sim.getTotalCiclosTroca() % custoTroca == 0,
                "Ciclos de troca devem ser multiplo exato de ctxCost");

    std::cout << "[PASS] testPreempcaoComCustoContexto OK (total ciclos troca: "
              << sim.getTotalCiclosTroca() << ")" << std::endl;
}

void testMulticoreConcorrente() {
    std::cout << "[TEST] testMulticoreConcorrente (2 nucleos simultaneos)..." << std::endl;

    SimulatorConfig cfg;
    cfg.numCores = 2;
    cfg.policy = SchedPolicy::FCFS;
    cfg.preemptive = false;
    cfg.ctxCost = 0;

    Simulator sim(cfg);

    auto pcb1 = std::make_shared<PCB>(1, "job1");
    auto mem1 = std::make_shared<ProcessMemory>(256);
    mem1->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 2}, {0x0B, 3}, {0x0C, 0}});
    pcb1->memoria = mem1;

    auto pcb2 = std::make_shared<PCB>(2, "job2");
    auto mem2 = std::make_shared<ProcessMemory>(256);
    mem2->loadProgram({0x100A, 0x110B, 0x2201, 0x320C, 0xF000},
                      {{0x0A, 4}, {0x0B, 6}, {0x0C, 0}});
    pcb2->memoria = mem2;

    sim.addProcess(pcb1);
    sim.addProcess(pcb2);

    sim.run();

    TEST_ASSERT(pcb1->estado == ProcessState::TERMINADO, "Job 1 finalizou");
    TEST_ASSERT(pcb2->estado == ProcessState::TERMINADO, "Job 2 finalizou");
    TEST_ASSERT(mem1->read(0x0C) == 5, "Memoria Job 1 = 5");
    TEST_ASSERT(mem2->read(0x0C) == 10, "Memoria Job 2 = 10");

    // Ambos os nucleos devem ter executado instrucoes
    TEST_ASSERT(sim.getCores()[0].getInstrucoes() > 0, "Nucleo 0 deve ter trabalhado");
    TEST_ASSERT(sim.getCores()[1].getInstrucoes() > 0, "Nucleo 1 deve ter trabalhado");

    // Tempo total de 2 nucleos executando 2 jobs de 8 ciclos em paralelo deve ser 8 ciclos (speedup ideal = 2x)
    TEST_ASSERT(sim.getClockGlobal() == 8, "Tempo global multicore com 2 jobs identicos deve ser 8 ciclos");

    std::cout << "[PASS] testMulticoreConcorrente OK (Clock global: "
              << sim.getClockGlobal() << " ciclos)" << std::endl;
}

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "   SUITE DE TESTES: TROCA DE CONTEXTO E SIM (A)  " << std::endl;
    std::cout << "==================================================" << std::endl;

    testSalvarRestaurarContextoCPU();
    testPreempcaoQuantumRoundRobin();
    testPreempcaoComCustoContexto();
    testMulticoreConcorrente();

    std::cout << "\nTODOS OS TESTES DE CONTEXTO PASSARAM COM SUCESSO!" << std::endl;
    return 0;
}

