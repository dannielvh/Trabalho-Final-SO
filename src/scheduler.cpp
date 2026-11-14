#include "scheduler.hpp"
#include <algorithm>
#include <stdexcept>

Scheduler::Scheduler(SchedPolicy pol) : policy(pol) {}

void Scheduler::add(std::shared_ptr<PCB> pcb) {
    if (pcb == nullptr) return;
    pcb->estado = ProcessState::PRONTO;
    readyQueue.push_back(pcb);
}

std::shared_ptr<PCB> Scheduler::pickNext(int /*coreId*/, uint32_t /*now*/) {
    if (readyQueue.empty()) {
        return nullptr;
    }

    std::shared_ptr<PCB> selected = nullptr;

    switch (policy) {
    case SchedPolicy::FCFS:
    case SchedPolicy::RR: {
        // FCFS e RR retiram da frente da fila circular/FIFO
        selected = readyQueue.front();
        readyQueue.pop_front();
        break;
    }

    case SchedPolicy::SJN: {
        // SJN: Seleciona o processo de menor burst (desempate por instante de chegada)
        auto itMelhor = readyQueue.begin();
        for (auto it = readyQueue.begin(); it != readyQueue.end(); ++it) {
            if ((*it)->burst < (*itMelhor)->burst) {
                itMelhor = it;
            } else if ((*it)->burst == (*itMelhor)->burst) {
                if ((*it)->instanteChegada < (*itMelhor)->instanteChegada) {
                    itMelhor = it;
                }
            }
        }
        selected = *itMelhor;
        readyQueue.erase(itMelhor);
        break;
    }

    case SchedPolicy::PRIORIDADE: {
        // Maior valor numérico indica maior prioridade (desempate por instante de chegada)
        auto itMelhor = readyQueue.begin();
        for (auto it = readyQueue.begin(); it != readyQueue.end(); ++it) {
            if ((*it)->prioridade > (*itMelhor)->prioridade) {
                itMelhor = it;
            } else if ((*it)->prioridade == (*itMelhor)->prioridade) {
                if ((*it)->instanteChegada < (*itMelhor)->instanteChegada) {
                    itMelhor = it;
                }
            }
        }
        selected = *itMelhor;
        readyQueue.erase(itMelhor);
        break;
    }
    }

    return selected;
}

void Scheduler::onQuantumExpired(std::shared_ptr<PCB> pcb, uint32_t /*now*/) {
    if (pcb != nullptr && !pcb->halted) {
        pcb->estado = ProcessState::PRONTO;
        readyQueue.push_back(pcb);
    }
}

bool Scheduler::empty() const {
    return readyQueue.empty();
}

size_t Scheduler::size() const {
    return readyQueue.size();
}

SchedPolicy Scheduler::getPolicy() const {
    return policy;
}

SchedPolicy Scheduler::parsePolicy(const std::string& name) {
    if (name == "fcfs" || name == "FCFS") return SchedPolicy::FCFS;
    if (name == "sjn" || name == "SJN") return SchedPolicy::SJN;
    if (name == "rr" || name == "RR") return SchedPolicy::RR;
    if (name == "priority" || name == "prioridade" || name == "PRIORIDADE") return SchedPolicy::PRIORIDADE;
    throw std::runtime_error("Scheduler::parsePolicy - Politica desconhecida: " + name);
}

std::string Scheduler::policyToString(SchedPolicy pol) {
    switch (pol) {
        case SchedPolicy::FCFS: return "FCFS";
        case SchedPolicy::SJN: return "SJN";
        case SchedPolicy::RR: return "RR";
        case SchedPolicy::PRIORIDADE: return "Prioridade";
        default: return "Desconhecido";
    }
}

