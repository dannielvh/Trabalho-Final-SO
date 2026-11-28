#ifndef PCB_HPP
#define PCB_HPP

#include "cpu/registers/register_bank.hpp"
#include "imemory.hpp"
#include <cstdint>
#include <string>
#include <vector>
#include <memory>

/**
 * ============================================================================
 * Estados do Processo no Ciclo de Vida do Sistema Operacional
 * ============================================================================
 */
enum class ProcessState {
    NOVO,        ///< Processo criado, ainda não inserido na fila de prontos
    PRONTO,      ///< Na fila de prontos aguardando alocação de CPU
    EXECUTANDO,  ///< Em execução ativa em um dos núcleos da CPU
    BLOQUEADO,   ///< Aguardando evento externo ou E/S
    TERMINADO    ///< Concluiu a execução com HALT ou abortado
};

/**
 * ============================================================================
 * Entrada da Tabela de Páginas (Integrado com Integrante B)
 * ============================================================================
 */
struct PageTableEntry {
    bool valido = false;        ///< Indica se a página está presente na memória física (RAM)
    uint16_t quadro = 0;        ///< Número do quadro na PhysicalMemory
    uint32_t lastAccess = 0;    ///< Contador / timestamp de acesso para LRU
    bool dirty = false;         ///< Bit de dirty (indica se a página foi modificada)
};

/**
 * ============================================================================
 * Tabela de Páginas do Processo (Mapeamento Lógico -> Físico)
 * ============================================================================
 */
struct PageTable {
    std::vector<PageTableEntry> entradas;
    explicit PageTable(size_t numPaginas = 16) : entradas(numPaginas) {}
};

/**
 * ============================================================================
 * @brief Bloco de Controle de Processo (Process Control Block - PCB)
 * ============================================================================
 * Representa todas as informações de controle, contexto e métricas de um
 * processo no simulador multicore.
 */
struct PCB {
    int pid = 0;                                ///< Identificador único do processo
    std::string nome;                           ///< Nome ou identificador textual do job
    ProcessState estado = ProcessState::NOVO;   ///< Estado atual do processo
    CPUContext contexto{};                      ///< Contexto salvo de registradores (R0..R7, PC, IR)
    bool halted = false;                        ///< Estado de parada da CPU (HALT)
    PageTable tabelaPaginas;                    ///< Tabela de páginas (campo combinado com Integrante B)

    int prioridade = 0;                         ///< Prioridade para escalonamento (.priority N)
    uint32_t burst = 0;                         ///< Estimativa de burst de CPU para SJN (.burst N)

    uint32_t instanteChegada = 0;               ///< Instante temporal em que o processo chegou
    int64_t instantePrimeiraExecucao = -1;      ///< Instante do primeiro ciclo executado em CPU (-1 = ainda não executou)
    uint32_t instanteTermino = 0;               ///< Instante temporal de término (HALT)

    uint32_t tempoCPU = 0;                      ///< Tempo total efetivamente gasto em CPU (ciclos úteis)
    uint32_t numTrocas = 0;                     ///< Quantidade de trocas de contexto sofridas pelo processo
    uint64_t instrucoesExecutadas = 0;          ///< Instruções concluídas pelo processo

    // Metadados adicionais
    std::shared_ptr<IMemory> memoria = nullptr; ///< Espaço de memória lógica vinculado ao processo

    explicit PCB(int id = 0, std::string nomeProcesso = "")
        : pid(id), nome(std::move(nomeProcesso)), tabelaPaginas(16) {
        contexto.PC = 0; // Endereço lógico inicial do processo é 0x0000
        contexto.IR = 0;
        contexto.R.fill(0);
    }

    // Métodos de métricas fundamentais
    uint32_t getTempoRetorno() const {
        return (instanteTermino >= instanteChegada) ? (instanteTermino - instanteChegada) : 0;
    }

    uint32_t getTempoEspera() const {
        uint32_t retorno = getTempoRetorno();
        return (retorno >= tempoCPU) ? (retorno - tempoCPU) : 0;
    }

    uint32_t getTempoResposta() const {
        if (instantePrimeiraExecucao < 0) return 0;
        return (static_cast<uint32_t>(instantePrimeiraExecucao) >= instanteChegada)
            ? (static_cast<uint32_t>(instantePrimeiraExecucao) - instanteChegada) : 0;
    }

    std::string estadoToString() const {
        switch (estado) {
            case ProcessState::NOVO: return "NOVO";
            case ProcessState::PRONTO: return "PRONTO";
            case ProcessState::EXECUTANDO: return "EXECUTANDO";
            case ProcessState::BLOQUEADO: return "BLOQUEADO";
            case ProcessState::TERMINADO: return "TERMINADO";
            default: return "DESCONHECIDO";
        }
    }
};

#endif // PCB_HPP
