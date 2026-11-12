#ifndef CORE_HPP
#define CORE_HPP

#include "cpu/cpu.hpp"
#include "pcb.hpp"
#include <memory>
#include <cstdint>

/**
 * ============================================================================
 * @brief Núcleo de Processamento (Core) da Arquitetura Multicore
 * ============================================================================
 * Representa uma unidade física de processamento com:
 * - CPU própria (ULA, RegisterBank, ControlUnit).
 * - Relógio local independente (relogioLocal).
 * - PCB atual em execução e rastreamento de processo anterior.
 * - Métricas locais: ciclos ocupados, ciclos de troca de contexto, instruções.
 * - Rotinas de carga (load) e descarga (unload) com troca de contexto e
 *   cobrança condicional de ctxCost.
 */
class Core {
private:
    int id;                             ///< Identificador do núcleo (0..N-1)
    CPU cpu;                            ///< Instância da CPU do núcleo
    uint32_t relogioLocal;              ///< Relógio local do núcleo em ciclos
    std::shared_ptr<PCB> pcbAtual;      ///< Processo atualmente carregado no núcleo
    int ultimoPid;                      ///< PID do processo anterior (para checagem de troca)
    uint32_t ciclosOcupados;            ///< Ciclos efetivamente gastos executando instruções
    uint32_t ciclosTroca;               ///< Ciclos gastos em trocas de contexto
    uint32_t instrucoes;                ///< Total de instruções executadas por este núcleo

public:
    explicit Core(int coreId = 0);

    int getId() const;
    uint32_t getRelogioLocal() const;
    void setRelogioLocal(uint32_t val);
    void avancarRelogio(uint32_t ciclos);

    uint32_t getCiclosOcupados() const;
    uint32_t getCiclosTroca() const;
    uint32_t getInstrucoes() const;

    std::shared_ptr<PCB> getPcbAtual() const;
    bool isIdle() const;
    bool isHalted() const;

    CPU& getCPU();
    const CPU& getCPU() const;

    /**
     * @brief Carrega um PCB para execução no núcleo.
     * Restaura registradores e estado de HALT do PCB na CPU.
     * Cobra o custo de troca de contexto (ctxCost) SE E SOMENTE SE houver
     * mudança de processo (PID diferente do anterior).
     * @param pcb Processo a carregar.
     * @param ctxCost Custo de troca de contexto configurado.
     */
    void load(std::shared_ptr<PCB> pcb, uint32_t ctxCost = 0);

    /**
     * @brief Descarrega o processo atualmente em execução.
     * Salva o contexto dos registradores e o estado de HALT no PCB.
     * @return O PCB descarregado (ou nullptr se o núcleo estava ocioso).
     */
    std::shared_ptr<PCB> unload();

    /**
     * @brief Executa um ciclo de instrução (step) do processo atual.
     * Avança o relógio local e atualiza as métricas do núcleo e do PCB.
     * @return Custo em ciclos da instrução executada.
     */
    uint32_t step();

    /**
     * @brief Reinicia as métricas e o estado do núcleo.
     */
    void reset();
};

#endif // CORE_HPP

