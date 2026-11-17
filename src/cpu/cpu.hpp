#ifndef CPU_HPP
#define CPU_HPP

#include "registers/register_bank.hpp"
#include "ula/ula.hpp"
#include "control/control_unit.hpp"
#include "../imemory.hpp"
#include "../defines.hpp"
#include <cstdint>
#include <iostream>
#include <ostream>

/**
 * ============================================================================
 * @brief Unidade Central de Processamento (CPU)
 * ============================================================================
 * Núcleo de execução computacional que integra:
 * - RegisterBank (banco de registradores R0..R7, PC, IR)
 * - ULA (cálculos aritméticos e lógicos)
 * - ControlUnit (orquestrador do ciclo Fetch -> Decode -> Execute)
 *
 * Atualizado para arquitetura multicore e memória lógica:
 * - Suporta troca rápida de contexto via getContext() / setContext().
 * - Opera sobre a interface IMemory com endereços lógicos (PC inicia em 0x0000).
 * - O método step() retorna o custo em ciclos de clock incorrido na instrução.
 */
class CPU {
private:
    RegisterBank regBank;     ///< Banco de Registradores (R0..R7, PC, IR)
    ULA ula;                  ///< Unidade Lógica e Aritmética
    ControlUnit controlUnit;  ///< Unidade de Controle modularizada

public:
    CPU();

    /** Reinicia a CPU (zera registradores, aponta PC lógico para 0x0000 e limpa o HALT) */
    void reset();

    /** Define o valor do Program Counter lógico */
    void setPC(uint16_t startAddress);

    /** Retorna true se a UC já processou um HALT */
    bool isHalted() const;

    /** Associa uma interface de memória lógica à CPU */
    void setMemory(IMemory* mem);
    IMemory* getMemory() const;

    /**
     * @brief step - Executa um ciclo completo de instrução sobre a memória informada.
     * @param memory Interface de memória lógica a ser acessada.
     * @return Custo total em ciclos de clock da instrução executada.
     */
    uint32_t step(IMemory& memory);

    /**
     * @brief step - Executa um ciclo completo sobre a memória previamente associada.
     * @return Custo total em ciclos de clock da instrução executada.
     */
    uint32_t step();

    /** Captura o contexto completo de registradores (CPUContext) */
    CPUContext getContext() const;

    /** Restaura o contexto completo de registradores a partir de um CPUContext */
    void setContext(const CPUContext& ctx);

    /** Exibe o estado atual da CPU em qualquer stream */
    void imprimirEstado(std::ostream& out = std::cout) const;

    /** Acesso ao Banco de Registradores */
    RegisterBank& getRegisterBank();
    const RegisterBank& getRegisterBank() const;

    /** Acesso à ULA */
    ULA& getULA();
    const ULA& getULA() const;

    /** Acesso à Unidade de Controle */
    ControlUnit& getControlUnit();
    const ControlUnit& getControlUnit() const;
};

#endif // CPU_HPP
