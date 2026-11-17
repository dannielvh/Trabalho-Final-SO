#ifndef IMEMORY_HPP
#define IMEMORY_HPP

#include <cstdint>

/**
 * ============================================================================
 * @brief Interface IMemory - Barramento de Memória Lógica
 * ============================================================================
 * Contrato arquitetural que desacopla a Unidade de Controle (ControlUnit) e
 * os Núcleos de processamento (Core) da implementação física da memória.
 *
 * Responsabilidades:
 * 1. Endereçamento Lógico Puro: a CPU/CU acessa apenas endereços lógicos
 *    (0x0000..0xFFFF), eliminando offsets físicos fixos (como o antigo +512).
 * 2. Custo em Ciclos de Clock: cada operação de leitura ou escrita contabiliza
 *    e acumula o custo em ciclos (ex.: 1 ciclo para acerto em RAM, +50 para
 *    falta de página / page fault na MMU).
 * 3. Integração Multicamada: implementada pela MMU (Integrante B) e por
 *    memórias de processo / adaptadores para testes e regressão de baseline.
 */
class IMemory {
public:
    virtual ~IMemory() = default;

    /**
     * @brief Lê uma palavra de 16 bits de um endereço lógico.
     * @param logicalAddress Endereço lógico a ser acessado.
     * @param cycles Acumulador de ciclos consumidos na operação.
     * @return Valor de 16 bits contido no endereço lógico.
     */
    virtual uint16_t read(uint16_t logicalAddress, uint32_t &cycles) = 0;

    /**
     * @brief Escreve uma palavra de 16 bits em um endereço lógico.
     * @param logicalAddress Endereço lógico de destino.
     * @param value Palavra de 16 bits a ser gravada.
     * @param cycles Acumulador de ciclos consumidos na operação.
     */
    virtual void write(uint16_t logicalAddress, uint16_t value, uint32_t &cycles) = 0;

    /**
     * @brief Sobrecarga de conveniência para leitura sem medição de ciclos.
     */
    virtual uint16_t read(uint16_t logicalAddress) {
        uint32_t dummy = 0;
        return read(logicalAddress, dummy);
    }

    /**
     * @brief Sobrecarga de conveniência para escrita sem medição de ciclos.
     */
    virtual void write(uint16_t logicalAddress, uint16_t value) {
        uint32_t dummy = 0;
        write(logicalAddress, value, dummy);
    }
};

#endif // IMEMORY_HPP

