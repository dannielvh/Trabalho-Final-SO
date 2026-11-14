#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

#include "pcb.hpp"
#include <memory>
#include <deque>
#include <string>

/**
 * Políticas de escalonamento suportadas pelo simulador
 */
enum class SchedPolicy {
    FCFS,
    SJN,
    RR,
    PRIORIDADE
};

/**
 * ============================================================================
 * @brief Interface Scheduler - Escalonador de Processos
 * ============================================================================
 * Contrato conforme especificado em divisao.pdf:
 * - add: insere processo na fila de prontos global.
 * - pickNext(coreId, now): seleciona o próximo processo para o núcleo.
 * - onQuantumExpired(pcb, now): preempção por quantum expirado.
 */
class IScheduler {
public:
    virtual ~IScheduler() = default;

    virtual void add(std::shared_ptr<PCB> pcb) = 0;
    virtual std::shared_ptr<PCB> pickNext(int coreId, uint32_t now) = 0;
    virtual void onQuantumExpired(std::shared_ptr<PCB> pcb, uint32_t now) = 0;
    virtual bool empty() const = 0;
    virtual size_t size() const = 0;
    virtual SchedPolicy getPolicy() const = 0;
};

/**
 * ============================================================================
 * @brief Implementação Padrão do Escalonador
 * ============================================================================
 * Suporta as políticas FCFS, SJN, RR e Prioridade sobre uma fila global.
 */
class Scheduler : public IScheduler {
private:
    SchedPolicy policy;
    std::deque<std::shared_ptr<PCB>> readyQueue;

public:
    explicit Scheduler(SchedPolicy pol = SchedPolicy::FCFS);

    void add(std::shared_ptr<PCB> pcb) override;
    std::shared_ptr<PCB> pickNext(int coreId, uint32_t now) override;
    void onQuantumExpired(std::shared_ptr<PCB> pcb, uint32_t now) override;

    bool empty() const override;
    size_t size() const override;
    SchedPolicy getPolicy() const override;

    static SchedPolicy parsePolicy(const std::string& name);
    static std::string policyToString(SchedPolicy pol);
};

#endif // SCHEDULER_HPP

