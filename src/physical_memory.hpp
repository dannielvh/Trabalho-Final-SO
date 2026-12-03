#ifndef PHYSICAL_MEMORY_HPP
#define PHYSICAL_MEMORY_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

/**
 * Memória física compartilhada por todos os processos.
 *
 * A RAM é dividida em quadros de tamanho fixo (page frames). O gerenciador de
 * memória é o único responsável por alocar e liberar quadros, mantendo o
 * mapeamento lógico -> físico nas tabelas de páginas de cada PCB.
 */
class PhysicalMemory {
public:
    PhysicalMemory(size_t frames, size_t frameSize);

    size_t frameCount() const;
    size_t frameSize() const;

    int allocateFrame();
    void freeFrame(int frame);
    bool isFrameFree(int frame) const;

    uint16_t read(int frame, size_t offset) const;
    void write(int frame, size_t offset, uint16_t value);

    void copyFromFrame(int frame, const std::vector<uint16_t>& source,
                       size_t sourceOffset, size_t count);
    void copyToVector(int frame, std::vector<uint16_t>& destination,
                      size_t destinationOffset, size_t count) const;

private:
    size_t frames_;
    size_t frameSize_;
    std::vector<uint16_t> data_;
    std::vector<bool> free_;

    size_t frameBase(int frame) const;
};

#endif // PHYSICAL_MEMORY_HPP
