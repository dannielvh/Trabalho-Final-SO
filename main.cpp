#include "src/simulator.hpp"
#include "src/process_memory.hpp"
#include "loader/parser.hpp"
#include "loader/clock_core.hpp"
#include "loader/reporter.hpp"
#include "loader/metrics.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>

int main(int argc, char* argv[]) {
    SimulatorConfig config;
    config.numCores = 1;
    config.policy = SchedPolicy::FCFS;
    config.preemptive = false;
    config.quantum = 10;
    config.ctxCost = 0;

    std::vector<std::string> listaJobs;
    std::string arquivoSaida = "output.dat";

    // Parser flexível de argumentos CLI
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--cores" && i + 1 < argc) {
            config.numCores = static_cast<size_t>(std::stoul(argv[++i]));
        } else if (arg == "--sched" && i + 1 < argc) {
            config.policy = Scheduler::parsePolicy(argv[++i]);
        } else if (arg == "--quantum" && i + 1 < argc) {
            config.quantum = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--preemptive") {
            config.preemptive = true;
        } else if (arg == "--nonpreemptive") {
            config.preemptive = false;
        } else if (arg == "--ctx-cost" && i + 1 < argc) {
            config.ctxCost = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--out" && i + 1 < argc) {
            arquivoSaida = argv[++i];
        } else if (arg == "--jobs") {
            while (i + 1 < argc && argv[i + 1][0] != '-') {
                listaJobs.push_back(argv[++i]);
            }
        } else if (arg[0] != '-') {
            listaJobs.push_back(arg);
        }
    }

    if (listaJobs.empty()) {
        listaJobs = {
            "tests/job1_soma.txt",
            "tests/job2_vetor.txt",
            "tests/job3_loop.txt"
        };
    }

    std::cout << "===================================================" << std::endl;
    std::cout << "[SIMULADOR RISC 16-BITS MULTICORE]" << std::endl;
    std::cout << "Nucleos: " << config.numCores
              << " | Politica: " << Scheduler::policyToString(config.policy)
              << " | Preemptivo: " << (config.preemptive ? "SIM" : "NAO")
              << " | Quantum: " << config.quantum
              << " | Custo Troca: " << config.ctxCost << " ciclos" << std::endl;
    std::cout << "===================================================" << std::endl;

    Simulator sim(config);
    const uint32_t PENALIDADE_DISCO_INICIAL = 50;

    std::vector<std::shared_ptr<PCB>> pcbs;

    for (size_t i = 0; i < listaJobs.size(); ++i) {
        JobData job;
        if (!JobParser::carregarArquivo(listaJobs[i], job)) {
            std::cerr << "[ERRO] Falha ao ler arquivo de job: " << listaJobs[i] << std::endl;
            continue;
        }

        auto mem = std::make_shared<ProcessMemory>(256);
        mem->loadProgram(job.instrucoes, job.variaveis);

        auto pcb = std::make_shared<PCB>(static_cast<int>(i) + 1, listaJobs[i]);
        pcb->memoria = mem;
        pcb->burst = static_cast<uint32_t>(job.instrucoes.size());
        pcb->instanteChegada = 0;

        pcbs.push_back(pcb);
        sim.addProcess(pcb);
    }

    // Se operando em modo não-preemptivo com 1 núcleo (reprodução de baseline),
    // simula a penalidade de I/O de disco da carga de cada job (50 ciclos).
    if (config.numCores == 1 && !config.preemptive) {
        for (size_t i = 0; i < pcbs.size(); ++i) {
            auto pcb = pcbs[i];
            std::cout << "Carregando Job " << pcb->pid << ": " << pcb->nome << "..." << std::endl;

            Simulator singleJobSim(config);
            singleJobSim.getCores()[0].avancarRelogio(PENALIDADE_DISCO_INICIAL);
            singleJobSim.addProcess(pcb);
            singleJobSim.run();

            uint32_t clockJob = pcb->tempoCPU + PENALIDADE_DISCO_INICIAL;
            uint32_t instrucoes = pcb->memoria ? static_cast<uint32_t>(pcb->contexto.PC) : 0;
            if (instrucoes == 0) instrucoes = pcb->tempoCPU;

            std::cout << "Execucao finalizada (HALT encontrado no PC 0x"
                      << std::hex << std::uppercase << pcb->contexto.PC << std::dec << ")." << std::endl;
            std::cout << "--- ESTADO DA CPU ---" << std::endl;
            std::cout << "PC: 0x" << std::hex << std::setw(4) << std::setfill('0') << pcb->contexto.PC
                      << " IR: 0x" << std::setw(4) << std::setfill('0') << pcb->contexto.IR << std::dec << std::endl;
            std::cout << "Registradores Gerais:" << std::endl;
            for (int r = 0; r < 8; r += 4) {
                std::cout << "R" << r << ": 0x" << std::hex << std::setw(4) << std::setfill('0') << pcb->contexto.R[r]
                          << "   R" << (r + 1) << ": 0x" << std::setw(4) << std::setfill('0') << pcb->contexto.R[r + 1]
                          << "   R" << (r + 2) << ": 0x" << std::setw(4) << std::setfill('0') << pcb->contexto.R[r + 2]
                          << "   R" << (r + 3) << ": 0x" << std::setw(4) << std::setfill('0') << pcb->contexto.R[r + 3]
                          << std::dec << std::endl;
            }
            std::cout << "--- ESTATISTICAS DO JOB ---" << std::endl;
            std::cout << "Instrucoes Executadas: " << pcb->contexto.PC << std::endl;
            std::cout << "Acessos a Memoria (RAM): " << pcb->tempoCPU << std::endl;
            std::cout << "Acessos ao Disco (I/O): 1" << std::endl;
            std::cout << "CLOCK TOTAL DESTE JOB: " << clockJob << " ciclos" << std::endl;
            std::cout << "===================================================" << std::endl;

            // Salva no output.dat
            JobMetrics met;
            met.idJob = pcb->pid;
            met.nomeJob = pcb->nome;
            met.instrucoesExecutadas = pcb->contexto.PC;
            met.acessosRAM = pcb->tempoCPU;
            met.acessosDisco = 1;
            met.clockTotal = clockJob;
            met.pcFinal = pcb->contexto.PC;
            met.irFinal = pcb->contexto.IR;
            for (int r = 0; r < 8; ++r) met.registradores[r] = pcb->contexto.R[r];
            met.erroKernel = false;
            Reporter::salvarOutputDat(arquivoSaida.c_str(), met);
        }
    } else {
        // Execução Multicore / Preemptiva
        sim.run();

        std::cout << "\n--- RELATORIO GERAL MULTICORE ---" << std::endl;
        std::cout << "Clock Global Consolidado: " << sim.getClockGlobal() << " ciclos" << std::endl;
        std::cout << "Instrucoes Totais: " << sim.getTotalInstrucoes() << std::endl;
        std::cout << "Ciclos Totais de Troca de Contexto: " << sim.getTotalCiclosTroca() << std::endl;

        std::cout << "\n--- METRICAS POR NUCLEO ---" << std::endl;
        for (const auto& core : sim.getCores()) {
            std::cout << "Nucleo " << core.getId() << ":"
                      << " Instrucoes=" << core.getInstrucoes()
                      << " | Ciclos Ocupados=" << core.getCiclosOcupados()
                      << " | Ciclos Troca=" << core.getCiclosTroca()
                      << " | Relogio Local=" << core.getRelogioLocal() << std::endl;
        }

        std::cout << "\n--- METRICAS POR PROCESSO ---" << std::endl;
        for (const auto& pcb : sim.getProcesses()) {
            std::cout << "PID " << pcb->pid << " (" << pcb->nome << "):"
                      << " Estado=" << pcb->estadoToString()
                      << " | Tempo CPU=" << pcb->tempoCPU
                      << " | Retorno=" << pcb->getTempoRetorno()
                      << " | Espera=" << pcb->getTempoEspera()
                      << " | Trocas=" << pcb->numTrocas
                      << " | Termino=" << pcb->instanteTermino << std::endl;
        }
        std::cout << "===================================================" << std::endl;
    }

    return 0;
}
