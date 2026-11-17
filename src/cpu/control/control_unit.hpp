#ifndef CONTROL_UNIT_HPP
#define CONTROL_UNIT_HPP

#include "../../defines.hpp"
#include "../../imemory.hpp"
#include "../registers/register_bank.hpp"
#include "../ula/ula.hpp"
#include <cstdint>

/**
 * Layout de bits adotado pela arquitetura RISC 16-bits:
 *   [15:12] opcode   | [11:8] regDest | [7:4] regF1 | [3:0] regF2
 *   Tipo I (LOAD/STORE/BEQ): [7:0] endereco (8 bits)
 *   JUMP (salto incondicional): [11:0] enderecoJump (12 bits)
 */
struct InstrucaoDecodificada {
    uint16_t opcode = 0;        ///< Bits [15:12] - Código da operação
    uint16_t regDest = 0;       ///< Bits [11:8]  - Registrador de destino (ou Fonte 1, em BEQ)
    uint16_t regF1 = 0;         ///< Bits [7:4]   - Primeiro registrador fonte
    uint16_t regF2 = 0;         ///< Bits [3:0]   - Segundo registrador fonte
    uint16_t endereco = 0;      ///< Bits [7:0]   - Endereço lógico imediato (Tipo I: LOAD/STORE/BEQ)
    uint16_t enderecoJump = 0;  ///< Bits [11:0] - Endereço lógico absoluto de destino (JUMP)
};

/**
 * ============================================================================
 * @brief Unidade de Controle (UC) Refatorada da CPU RISC 16-bits
 * ============================================================================
 * Responsabilidades:
 * 1. Acesso à Memória Lógica (IMemory): todas as leituras e escritas
 *    usam endereços lógicos puros. O deslocamento físico (+512) foi removido.
 * 2. Custo em Ciclos Desacoplado: removeu-se todas as variáveis globais
 *    (instExecutadas, clockGlobal). O método step() calcula e devolve o custo
 *    em ciclos de clock da instrução executada.
 * 3. Delegação: comanda RegisterBank, ULA e IMemory sem efetuar cálculos
 *    ou assumir detalhes da camada física.
 */
class ControlUnit {
private:
    bool haltStatus;            ///< Flag de parada (true quando um HALT foi processado)
    IMemory* currentMemory;     ///< Ponteiro para interface de memória lógica associada

    void dispararULA(RegisterBank &regBank, ULA &ula, uint16_t opcode,
                     uint16_t regDest, uint16_t regF1, uint16_t regF2);

public:
    ControlUnit();

    /** Reinicia a Unidade de Controle (limpa a flag de HALT). */
    void reset();

    /** Retorna true se a UC processou um HALT. */
    bool isHalted() const;

    /** Define o status de parada da UC (usado na restauração de contexto do PCB). */
    void setHalted(bool halted);

    /** Associa uma memória lógica padrão à Unidade de Controle. */
    void setMemory(IMemory* mem);

    /** Retorna a memória lógica associada. */
    IMemory* getMemory() const;

    /**
     * @brief Etapa de BUSCA (Fetch).
     * Lê a instrução apontada pelo PC lógico, grava no IR e incrementa o PC.
     * @param regBank Banco de registradores da CPU.
     * @param memory Interface de memória lógica.
     * @param cycles Acumulador de ciclos consumidos.
     * @return Instrução buscada.
     */
    uint16_t fetch(RegisterBank &regBank, IMemory &memory, uint32_t &cycles);
    uint16_t fetch(RegisterBank &regBank);

    /**
     * @brief Etapa de DECODIFICAÇÃO (Decode).
     * Isola opcode e campos da instrução por mascaramento de bits.
     */
    InstrucaoDecodificada decode(uint16_t IR) const;

    /**
     * @brief Etapa de EXECUÇÃO (Execute).
     * Executa a instrução decodificada comandando ULA, registradores ou memória lógica.
     * @param instr Instrução decodificada.
     * @param regBank Banco de registradores.
     * @param ula Unidade Lógica e Aritmética.
     * @param memory Interface de memória lógica.
     * @param cycles Acumulador de ciclos consumidos.
     */
    void execute(const InstrucaoDecodificada &instr, RegisterBank &regBank,
                 ULA &ula, IMemory &memory, uint32_t &cycles);
    void execute(const InstrucaoDecodificada &instr, RegisterBank &regBank,
                 ULA &ula);

    /**
     * @brief Executa um ciclo completo de instrução (Fetch -> Decode -> Execute).
     * @return Custo total em ciclos de clock consumido pela instrução.
     */
    uint32_t step(RegisterBank &regBank, ULA &ula, IMemory &memory);
    uint32_t step(RegisterBank &regBank, ULA &ula);
};

#endif // CONTROL_UNIT_HPP
