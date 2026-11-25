#ifndef SIMULATOR_HPP
#define SIMULATOR_HPP

#include "core.hpp"
#include "pcb.hpp"
#include "scheduler.hpp"
#include <vector>
#include <deque>
#include <memory>
#include <cstddef>
#include <cstdint>
#include <string>

/** Intervalo de execução de um processo em um núcleo (fim exclusivo). */
struct TraceEvent {
    int coreId = -1;
    int pid = -1;
    std::string jobName;
    uint32_t startCycle = 0;
    uint32_t endCycle = 0;
};

/**
 * Configuração global do simulador
 */
struct SimulatorConfig {
    size_t numCores = 1;                     ///< Quantidade de núcleos (-cores N)
    SchedPolicy policy = SchedPolicy::FCFS;  ///< Política de escalonamento (-sched)
    bool preemptive = false;                 ///< Modo preemptivo (-preemptive / -nonpreemptive)
    uint32_t quantum = 10;                   ///< Tamanho do quantum em ciclos (-quantum Q)
    uint32_t ctxCost = 0;                    ///< Custo em ciclos de troca de contexto (-ctx-cost C)
    size_t frames = 0;                       ///< Quadros físicos solicitados (-frames N; backend de B)
    uint8_t offsetBits = 8;                  ///< Bits de offset (-offset-bits N; backend de B)
    std::string replacement = "fifo";        ///< Política solicitada (-repl fifo|lru; backend de B)
};

/**
 * ============================================================================
 * @brief Simulador Multicore Dirigido a Eventos (Thread Única)
 * ============================================================================
 * Responsabilidades:
 * 1. Simulação Determinística: opera em thread única, avançando a cada iteração
 *    o núcleo com o menor relógio local. Em caso de empate temporal, o núcleo
 *    com menor ID tem precedência.
 * 2. Gestão de Filas e Preempção: gerencia a fila de chegadas e interage com o
 *    Scheduler para alocação de processos e preempção de quantum.
 * 3. Troca de Contexto Condicional: cobra o custo de troca de contexto (ctxCost)
 *    estritamente quando há substituição de processo em um núcleo.
 * 4. Condição de Término: finaliza quando a fila de processos esvazia e todos
 *    os núcleos tornam-se ociosos.
 */
class Simulator {
private:
    SimulatorConfig config;
    std::vector<Core> cores;
    std::unique_ptr<IScheduler> scheduler;
    std::vector<std::shared_ptr<PCB>> todosProcessos;
    std::deque<std::shared_ptr<PCB>> chegadasFuturas;
    std::vector<uint32_t> quantumExecutado;
    std::vector<TraceEvent> trace;

    void processarChegadas(uint32_t clockAtual);
    int escolherNucleoMenorRelogio() const;

public:
    explicit Simulator(SimulatorConfig cfg);

    /**
     * @brief Adiciona um processo ao simulador.
     */
    void addProcess(std::shared_ptr<PCB> pcb);

    /**
     * @brief Executa a simulação completa até a conclusão de todos os jobs.
     */
    void run();

    /** Acesso aos núcleos */
    const std::vector<Core>& getCores() const;
    std::vector<Core>& getCores();

    /** Acesso a todos os processos gerenciados */
    const std::vector<std::shared_ptr<PCB>>& getProcesses() const;

    /** Relógio global consolidado (máximo entre os relógios locais dos núcleos) */
    uint32_t getClockGlobal() const;

    /** Total de instruções executadas por todos os núcleos */
    uint32_t getTotalInstrucoes() const;

    /** Total de ciclos ocupados somados de todos os núcleos */
    uint32_t getTotalCiclosOcupados() const;

    /** Total de ciclos de troca de contexto somados de todos os núcleos */
    uint32_t getTotalCiclosTroca() const;

    /** Trace bruto, um intervalo para cada instrução executada. */
    const std::vector<TraceEvent>& getTrace() const;
};

#endif // SIMULATOR_HPP

