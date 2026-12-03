#include "core.hpp"
#include <stdexcept>

Core::Core(int coreId)
    : id(coreId), relogioLocal(0), pcbAtual(nullptr), ultimoPid(-1),
      ciclosOcupados(0), ciclosTroca(0), instrucoes(0) {
    cpu.reset();
}

int Core::getId() const {
    return id;
}

uint32_t Core::getRelogioLocal() const {
    return relogioLocal;
}

void Core::setRelogioLocal(uint32_t val) {
    relogioLocal = val;
}

void Core::avancarRelogio(uint32_t ciclos) {
    relogioLocal += ciclos;
}

uint32_t Core::getCiclosOcupados() const {
    return ciclosOcupados;
}

uint32_t Core::getCiclosTroca() const {
    return ciclosTroca;
}

uint32_t Core::getInstrucoes() const {
    return instrucoes;
}

std::shared_ptr<PCB> Core::getPcbAtual() const {
    return pcbAtual;
}

bool Core::isIdle() const {
    return (pcbAtual == nullptr);
}

bool Core::isHalted() const {
    return (pcbAtual != nullptr && (pcbAtual->halted || cpu.isHalted()));
}

CPU& Core::getCPU() {
    return cpu;
}

const CPU& Core::getCPU() const {
    return cpu;
}

void Core::load(std::shared_ptr<PCB> pcb, uint32_t ctxCost) {
    if (pcbAtual != nullptr && pcbAtual != pcb) {
        unload();
    }

    if (pcb == nullptr) {
        return;
    }

    // Regra do projeto: cobrar -ctx-cost só se mudar de processo
    if (ultimoPid != -1 && ultimoPid != pcb->pid && ctxCost > 0) {
        relogioLocal += ctxCost;
        ciclosTroca += ctxCost;
        pcb->numTrocas++;
    }

    pcbAtual = pcb;
    ultimoPid = pcb->pid;
    pcbAtual->estado = ProcessState::EXECUTANDO;

    if (pcbAtual->instantePrimeiraExecucao < 0) {
        pcbAtual->instantePrimeiraExecucao = static_cast<int64_t>(relogioLocal);
    }

    // Restaura o contexto de hardware (R0..R7, PC, IR) e status de HALT
    cpu.setContext(pcbAtual->contexto);
    cpu.getControlUnit().setHalted(pcbAtual->halted);
}

std::shared_ptr<PCB> Core::unload() {
    if (pcbAtual == nullptr) {
        return nullptr;
    }

    // Salva o contexto atual da CPU no PCB
    pcbAtual->contexto = cpu.getContext();
    pcbAtual->halted = cpu.isHalted();

    if (pcbAtual->halted) {
        pcbAtual->estado = ProcessState::TERMINADO;
        pcbAtual->instanteTermino = relogioLocal;
    } else if (pcbAtual->estado == ProcessState::EXECUTANDO) {
        pcbAtual->estado = ProcessState::PRONTO;
    }

    auto descarregado = pcbAtual;
    pcbAtual = nullptr;
    return descarregado;
}

uint32_t Core::step() {
    if (pcbAtual == nullptr || pcbAtual->halted || cpu.isHalted()) {
        return 0;
    }

    if (pcbAtual->memoria == nullptr) {
        throw std::runtime_error("Core::step - PCB " + std::to_string(pcbAtual->pid) +
                                 " nao possui interface de memoria vinculada!");
    }

    uint32_t cost = cpu.step(*(pcbAtual->memoria));

    relogioLocal += cost;
    ciclosOcupados += cost;
    pcbAtual->tempoCPU += cost;
    pcbAtual->instrucoesExecutadas++;
    instrucoes++;

    if (cpu.isHalted()) {
        pcbAtual->halted = true;
        pcbAtual->estado = ProcessState::TERMINADO;
        pcbAtual->instanteTermino = relogioLocal;
    }

    return cost;
}

void Core::reset() {
    relogioLocal = 0;
    pcbAtual = nullptr;
    ultimoPid = -1;
    ciclosOcupados = 0;
    ciclosTroca = 0;
    instrucoes = 0;
    cpu.reset();
}

