#include "simulator.hpp"
#include <algorithm>
#include <iostream>

Simulator::Simulator(SimulatorConfig cfg)
    : config(cfg), scheduler(std::make_unique<Scheduler>(cfg.policy)) {
    size_t n = (cfg.numCores == 0) ? 1 : cfg.numCores;
    cores.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        cores.emplace_back(static_cast<int>(i));
    }
    quantumExecutado.assign(n, 0);
}

void Simulator::addProcess(std::shared_ptr<PCB> pcb) {
    if (pcb == nullptr) return;
    todosProcessos.push_back(pcb);
    chegadasFuturas.push_back(pcb);
}

int Simulator::escolherNucleoMenorRelogio() const {
    int bestId = 0;
    uint32_t minClock = cores[0].getRelogioLocal();
    for (size_t i = 1; i < cores.size(); ++i) {
        if (cores[i].getRelogioLocal() < minClock) {
            minClock = cores[i].getRelogioLocal();
            bestId = static_cast<int>(i);
        }
    }
    return bestId;
}

void Simulator::processarChegadas(uint32_t clockAtual) {
    while (!chegadasFuturas.empty() && chegadasFuturas.front()->instanteChegada <= clockAtual) {
        scheduler->add(chegadasFuturas.front());
        chegadasFuturas.pop_front();
    }
}

void Simulator::run() {
    trace.clear();
    // Ordena processos futuros por instante de chegada (empate por PID)
    std::sort(chegadasFuturas.begin(), chegadasFuturas.end(),
              [](const std::shared_ptr<PCB>& a, const std::shared_ptr<PCB>& b) {
                  if (a->instanteChegada != b->instanteChegada)
                      return a->instanteChegada < b->instanteChegada;
                  return a->pid < b->pid;
              });

    while (true) {
        // Verificar condição de parada: fila esvaziou e núcleos ociosos
        bool todosOciosos = true;
        for (const auto& c : cores) {
            if (!c.isIdle()) {
                todosOciosos = false;
                break;
            }
        }

        if (chegadasFuturas.empty() && scheduler->empty() && todosOciosos) {
            break; // Simulação concluída
        }

        // Seleciona o núcleo com menor relógio local (empate por menor id)
        int coreId = escolherNucleoMenorRelogio();
        Core& core = cores[coreId];
        uint32_t currentClock = core.getRelogioLocal();

        // 1. Processar chegadas até o momento temporal do núcleo escolhido
        processarChegadas(currentClock);

        // 2. Núcleo ocioso: tentar alocar próximo processo pronto
        if (core.isIdle()) {
            auto pcb = scheduler->pickNext(core.getId(), currentClock);
            if (pcb != nullptr) {
                core.load(pcb, config.ctxCost);
                quantumExecutado[coreId] = 0;
            } else {
                // Nenhum processo pronto no momento currentClock
                if (!chegadasFuturas.empty()) {
                    uint32_t proxChegada = chegadasFuturas.front()->instanteChegada;
                    bool outrosAtivos = false;
                    for (size_t i = 0; i < cores.size(); ++i) {
                        if (static_cast<int>(i) != coreId && !cores[i].isIdle()) {
                            outrosAtivos = true;
                            break;
                        }
                    }

                    if (!outrosAtivos) {
                        core.setRelogioLocal(proxChegada);
                        processarChegadas(proxChegada);
                    } else {
                        // Avança até o relógio do núcleo ativo mais atrasado
                        uint32_t minOutro = UINT32_MAX;
                        for (size_t i = 0; i < cores.size(); ++i) {
                            if (static_cast<int>(i) != coreId && !cores[i].isIdle()) {
                                if (cores[i].getRelogioLocal() < minOutro) {
                                    minOutro = cores[i].getRelogioLocal();
                                }
                            }
                        }
                        if (minOutro != UINT32_MAX && minOutro > currentClock) {
                            core.setRelogioLocal(minOutro);
                        } else {
                            core.setRelogioLocal(currentClock + 1);
                        }
                    }
                } else {
                    // Sem chegadas futuras pendentes
                    bool outrosAtivos = false;
                    uint32_t minOutro = UINT32_MAX;
                    for (size_t i = 0; i < cores.size(); ++i) {
                        if (static_cast<int>(i) != coreId && !cores[i].isIdle()) {
                            outrosAtivos = true;
                            if (cores[i].getRelogioLocal() < minOutro) {
                                minOutro = cores[i].getRelogioLocal();
                            }
                        }
                    }
                    if (outrosAtivos && minOutro != UINT32_MAX && minOutro > currentClock) {
                        core.setRelogioLocal(minOutro);
                    } else if (outrosAtivos) {
                        core.setRelogioLocal(currentClock + 1);
                    } else {
                        break;
                    }
                }
                continue;
            }
        }

        // 3. Executa um ciclo de instrução
        const auto process = core.getPcbAtual();
        const uint32_t startCycle = core.getRelogioLocal();
        uint32_t stepCost = core.step();
        if (process != nullptr && stepCost > 0) {
            trace.push_back({core.getId(), process->pid, process->nome,
                             startCycle, core.getRelogioLocal()});
        }
        quantumExecutado[coreId] += stepCost;

        // 4. Se o processo encontrou HALT, descarrega
        if (core.isHalted()) {
            core.unload();
            quantumExecutado[coreId] = 0;
        }
        // 5. Se o quantum expirou em modo preemptivo, devolve ao escalonador
        else if (config.preemptive && config.quantum > 0 &&
                 quantumExecutado[coreId] >= config.quantum) {
            auto pcbPreemptado = core.unload();
            scheduler->onQuantumExpired(pcbPreemptado, core.getRelogioLocal());
            quantumExecutado[coreId] = 0;
        }
    }
}

const std::vector<Core>& Simulator::getCores() const {
    return cores;
}

std::vector<Core>& Simulator::getCores() {
    return cores;
}

const std::vector<std::shared_ptr<PCB>>& Simulator::getProcesses() const {
    return todosProcessos;
}

uint32_t Simulator::getClockGlobal() const {
    uint32_t maxClock = 0;
    for (const auto& c : cores) {
        if (c.getRelogioLocal() > maxClock) {
            maxClock = c.getRelogioLocal();
        }
    }
    return maxClock;
}

uint32_t Simulator::getTotalInstrucoes() const {
    uint32_t total = 0;
    for (const auto& c : cores) {
        total += c.getInstrucoes();
    }
    return total;
}

uint32_t Simulator::getTotalCiclosOcupados() const {
    uint32_t total = 0;
    for (const auto& c : cores) {
        total += c.getCiclosOcupados();
    }
    return total;
}

uint32_t Simulator::getTotalCiclosTroca() const {
    uint32_t total = 0;
    for (const auto& c : cores) {
        total += c.getCiclosTroca();
    }
    return total;
}

const std::vector<TraceEvent>& Simulator::getTrace() const {
    return trace;
}

