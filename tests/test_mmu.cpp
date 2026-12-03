#include "../src/memory_system.hpp"
#include "../src/mmu.hpp"
#include "../src/process_memory.hpp"

#include <iostream>
#include <memory>
#include <stdexcept>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__ << " - " << msg << std::endl; \
            std::exit(1); \
        } \
    } while(0)

namespace {

std::shared_ptr<ProcessMemory> makeMemory(uint16_t base) {
    auto memory = std::make_shared<ProcessMemory>(8);
    for (size_t i = 0; i < 8; ++i) {
        memory->rawWrite(i, static_cast<uint16_t>(base + i));
    }
    return memory;
}

} // namespace

void testTraducaoEFaltaDePagina() {
    std::cout << "[TEST] testTraducaoEFaltaDePagina..." << std::endl;
    auto system = std::make_shared<MemorySystem>(2, 4, "fifo");

    auto memory = makeMemory(0x100);
    PageTable table(2);
    system->registerProcess(1, &table, memory);
    TEST_ASSERT(table.entradas.size() == 2, "Tabela deve ter 2 paginas para 8 palavras e pagina 4");

    MMU mmu(system, 1);

    uint32_t cycles = 0;
    TEST_ASSERT(mmu.read(0, cycles) == 0x100, "Leitura deve retornar dado do backing store");
    TEST_ASSERT(cycles == 51, "Falta de pagina deve custar 50 + 1 de RAM");
    TEST_ASSERT(system->getStats().faults == 1, "Deve contabilizar 1 falta de pagina");
    TEST_ASSERT(system->getStats().hits == 0, "Nao deve contabilizar hit na primeira leitura");

    cycles = 0;
    TEST_ASSERT(mmu.read(1, cycles) == 0x101, "Segunda leitura deve funcionar");
    TEST_ASSERT(cycles == 1, "Leitura com pagina presente deve custar 1 ciclo");
    TEST_ASSERT(system->getStats().hits == 1, "Deve contabilizar 1 hit");

    cycles = 0;
    mmu.write(2, 0xABC, cycles);
    TEST_ASSERT(cycles == 1, "Escrita em pagina presente deve custar 1 ciclo");
    TEST_ASSERT(mmu.read(2) == 0xABC, "Escrita deve ser visivel na leitura");

    cycles = 0;
    TEST_ASSERT(mmu.read(4, cycles) == 0x104, "Leitura da segunda pagina deve funcionar");
    TEST_ASSERT(cycles == 51, "Segunda pagina deve gerar nova falta");
    TEST_ASSERT(system->getStats().faults == 2, "Devem existir 2 faltas apos acessar duas paginas");
    std::cout << "[PASS] testTraducaoEFaltaDePagina OK" << std::endl;
}

void testSubstituicaoFifoEIsolamento() {
    std::cout << "[TEST] testSubstituicaoFifoEIsolamento..." << std::endl;
    auto system = std::make_shared<MemorySystem>(2, 4, "fifo");

    auto memory1 = makeMemory(0x100);
    auto memory2 = makeMemory(0x200);
    PageTable table1(2);
    PageTable table2(2);
    system->registerProcess(1, &table1, memory1);
    system->registerProcess(2, &table2, memory2);

    MMU mmu1(system, 1);
    MMU mmu2(system, 2);

    uint32_t cycles = 0;
    TEST_ASSERT(mmu1.read(0, cycles) == 0x100, "Processo 1 deve ler sua pagina 0");
    cycles = 0;
    TEST_ASSERT(mmu1.read(4, cycles) == 0x104, "Processo 1 deve ler sua pagina 1");
    TEST_ASSERT(system->getStats().replacements == 0, "Sem substituicoes enquanto ha quadros livres");

    cycles = 0;
    TEST_ASSERT(mmu2.read(0, cycles) == 0x200, "Processo 2 deve ler sua propria pagina 0");
    TEST_ASSERT(cycles == 51, "Substituicao deve contabilizar falta de pagina");
    TEST_ASSERT(system->getStats().replacements == 1, "FIFO deve substituir um quadro");
    TEST_ASSERT(!table1.entradas[0].valido, "Pagina 0 do processo 1 deve ser invalidada");
    TEST_ASSERT(table1.entradas[1].valido, "Pagina 1 do processo 1 deve permanecer valida");

    cycles = 0;
    TEST_ASSERT(mmu1.read(0, cycles) == 0x100, "Processo 1 deve recarregar sua pagina 0");
    TEST_ASSERT(cycles == 51, "Recarga deve gerar nova falta");
    TEST_ASSERT(system->getStats().replacements == 2, "Deve ocorrer a segunda substituicao");
    TEST_ASSERT(mmu2.read(0) == 0x200, "Processo 2 nao deve enxergar dados do processo 1");
    TEST_ASSERT(mmu1.read(4) == 0x104, "Processo 1 nao deve enxergar dados do processo 2");
    std::cout << "[PASS] testSubstituicaoFifoEIsolamento OK" << std::endl;
}

void testLruEscolheVitimaCorreta() {
    std::cout << "[TEST] testLruEscolheVitimaCorreta..." << std::endl;
    auto system = std::make_shared<MemorySystem>(2, 4, "lru");

    auto memoryA = makeMemory(0x300);
    auto memoryB = makeMemory(0x400);
    PageTable tableA(2);
    PageTable tableB(1);
    system->registerProcess(1, &tableA, memoryA);
    system->registerProcess(2, &tableB, memoryB);

    MMU mmuA(system, 1);
    MMU mmuB(system, 2);

    uint32_t cycles = 0;
    mmuA.read(0, cycles);
    cycles = 0;
    mmuA.read(4, cycles);
    cycles = 0;
    mmuA.read(0, cycles);

    cycles = 0;
    TEST_ASSERT(mmuB.read(0, cycles) == 0x400, "Processo B deve carregar sua pagina");
    TEST_ASSERT(system->getStats().replacements == 1, "LRU deve substituir uma pagina");
    TEST_ASSERT(tableA.entradas[0].valido, "LRU deve preservar pagina acessada recentemente");
    TEST_ASSERT(!tableA.entradas[1].valido, "LRU deve remover pagina menos recente");

    cycles = 0;
    mmuA.read(0, cycles);
    TEST_ASSERT(cycles == 1, "Pagina 0 de A deve continuar na RAM");
    std::cout << "[PASS] testLruEscolheVitimaCorreta OK" << std::endl;
}

void testSegfault() {
    std::cout << "[TEST] testSegfault..." << std::endl;
    auto system = std::make_shared<MemorySystem>(1, 4, "fifo");
    auto memory = makeMemory(0x500);
    PageTable table(2);
    system->registerProcess(1, &table, memory);
    MMU mmu(system, 1);

    bool threw = false;
    try {
        mmu.read(8);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    TEST_ASSERT(threw, "Acesso fora do limite logico deve lancar SEGFAULT");

    threw = false;
    try {
        mmu.write(8, 0x1);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    TEST_ASSERT(threw, "Escrita fora do limite logico deve lancar SEGFAULT");
    std::cout << "[PASS] testSegfault OK" << std::endl;
}

int main() {
    std::cout << "=== Testes da MMU e Memoria Paginada ===" << std::endl;
    testTraducaoEFaltaDePagina();
    testSubstituicaoFifoEIsolamento();
    testLruEscolheVitimaCorreta();
    testSegfault();
    std::cout << "=== Todos os testes de memoria paginada passaram ===" << std::endl;
    return 0;
}
