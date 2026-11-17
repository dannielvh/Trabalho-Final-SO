#include "../src/simulator.hpp"
#include "../src/process_memory.hpp"
#include "../loader/parser.hpp"
#include <iostream>
#include <cassert>
#include <vector>
#include <string>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__ << " - " << msg << std::endl; \
            std::exit(1); \
        } \
    } while(0)

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "  TESTE DE REGRESSAO DO BASELINE (Tag v1-baseline)" << std::endl;
    std::cout << "  Parametros: -cores 1 -sched fcfs -nonpreemptive " << std::endl;
    std::cout << "==================================================" << std::endl;

    const std::vector<std::string> caminhosJobs = {
        "tests/job1_soma.txt",
        "tests/job2_vetor.txt",
        "tests/job3_loop.txt"
    };

    const std::vector<uint32_t> ciclosEsperados = { 58, 59, 73 };
    const uint32_t PENALIDADE_DISCO_INICIAL = 50;

    std::vector<uint32_t> ciclosObtidos;

    for (size_t i = 0; i < caminhosJobs.size(); ++i) {
        JobData job;
        bool carregou = JobParser::carregarArquivo(caminhosJobs[i], job);
        TEST_ASSERT(carregou, "Falha ao carregar arquivo de job: " + caminhosJobs[i]);

        // Configuração do baseline: 1 núcleo, FCFS, não-preemptivo
        SimulatorConfig cfg;
        cfg.numCores = 1;
        cfg.policy = SchedPolicy::FCFS;
        cfg.preemptive = false;
        cfg.ctxCost = 0;

        Simulator sim(cfg);

        // Criar espaço de memória lógica e carregar programa e dados
        auto mem = std::make_shared<ProcessMemory>(256);
        mem->loadProgram(job.instrucoes, job.variaveis);

        auto pcb = std::make_shared<PCB>(static_cast<int>(i) + 1, caminhosJobs[i]);
        pcb->memoria = mem;

        // Simulando a penalidade de I/O de disco da carga inicial (50 ciclos conforme baseline)
        sim.getCores()[0].avancarRelogio(PENALIDADE_DISCO_INICIAL);

        sim.addProcess(pcb);
        sim.run();

        uint32_t totalCiclosJob = pcb->tempoCPU + PENALIDADE_DISCO_INICIAL;
        ciclosObtidos.push_back(totalCiclosJob);

        std::cout << "Job " << (i + 1) << " (" << caminhosJobs[i] << "): "
                  << totalCiclosJob << " ciclos (Esperado: "
                  << ciclosEsperados[i] << " ciclos)" << std::endl;

        TEST_ASSERT(totalCiclosJob == ciclosEsperados[i],
                    "Contagem de ciclos divergente do baseline para o Job " + std::to_string(i + 1));
    }

    std::cout << "\n==================================================" << std::endl;
    std::cout << "  REGRESSAO DO BASELINE VALIDADA COM EXCELENCIA! " << std::endl;
    std::cout << "  58 / 59 / 73 ciclos reproduzidos fielmente.   " << std::endl;
    std::cout << "==================================================" << std::endl;
    return 0;
}

