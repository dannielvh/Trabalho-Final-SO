#ifndef PROCESS_MEMORY_HPP
#define PROCESS_MEMORY_HPP

#include "imemory.hpp"
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <string>

/**
 * ============================================================================
 * @brief ProcessMemory - Implementação de Memória Lógica de Processo
 * ============================================================================
 * Representa o espaço de endereçamento lógico privativo de um processo.
 * Em conformidade com a especificação (espaço lógico útil padrão de 256 palavras).
 *
 * Características:
 * - Implementa a interface IMemory.
 * - Cada leitura/escrita consome 1 ciclo de clock de acesso à RAM.
 * - Lança SEGFAULT caso o acesso ultrapasse o limite do espaço lógico útil.
 */
class ProcessMemory : public IMemory {
public:
    static constexpr size_t DEFAULT_LOGICAL_SIZE = 256;

private:
    std::vector<uint16_t> storage;
    size_t limit;
    uint32_t ramAccessCost;

public:
    explicit ProcessMemory(size_t logicalSize = DEFAULT_LOGICAL_SIZE, uint32_t accessCost = 1);

    uint16_t read(uint16_t logicalAddress, uint32_t &cycles) override;
    void write(uint16_t logicalAddress, uint16_t value, uint32_t &cycles) override;

    uint16_t read(uint16_t logicalAddress) override;
    void write(uint16_t logicalAddress, uint16_t value) override;

    void loadProgram(const std::vector<uint16_t>& instrucoes,
                     const std::vector<std::pair<uint16_t, uint16_t>>& variaveis);

    void reset();
    size_t size() const;
    const std::vector<uint16_t>& getStorage() const;

    uint16_t rawRead(size_t index) const;
    void rawWrite(size_t index, uint16_t value);
};

#endif // PROCESS_MEMORY_HPP

