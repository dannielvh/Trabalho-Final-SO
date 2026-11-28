#include "../src/fifo_policy.hpp"
#include "../src/lru_policy.hpp"
#include "../src/replacement_policy.hpp"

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

void testFifo() {
    std::cout << "[TEST] testFifo..." << std::endl;
    FifoPolicy policy;
    TEST_ASSERT(policy.pickVictim() == -1, "FIFO vazio nao deve ter vitima");

    policy.onLoad(0);
    policy.onLoad(1);
    policy.onLoad(2);
    TEST_ASSERT(policy.pickVictim() == 0, "FIFO deve escolher o primeiro carregado");
    policy.onAccess(0);
    TEST_ASSERT(policy.pickVictim() == 0, "Acesso nao deve reordenar FIFO");

    policy.onFree(0);
    TEST_ASSERT(policy.pickVictim() == 1, "FIFO deve remover quadro liberado da fila");
    policy.onLoad(3);
    TEST_ASSERT(policy.pickVictim() == 1, "FIFO deve manter a ordem de carga");

    policy.reset();
    TEST_ASSERT(policy.pickVictim() == -1, "FIFO resetado deve estar vazio");
    std::cout << "[PASS] testFifo OK" << std::endl;
}

void testLru() {
    std::cout << "[TEST] testLru..." << std::endl;
    LruPolicy policy;
    TEST_ASSERT(policy.pickVictim() == -1, "LRU vazio nao deve ter vitima");

    policy.onLoad(0);
    policy.onLoad(1);
    policy.onLoad(2);
    TEST_ASSERT(policy.pickVictim() == 0, "LRU deve escolher o menos recentemente usado");

    policy.onAccess(0);
    TEST_ASSERT(policy.pickVictim() == 1, "Acesso deve renovar a pagina 0");

    policy.onAccess(1);
    TEST_ASSERT(policy.pickVictim() == 2, "Acesso deve renovar a pagina 1");

    policy.onFree(2);
    TEST_ASSERT(policy.pickVictim() == 0, "LRU deve remover quadro liberado");

    policy.reset();
    TEST_ASSERT(policy.pickVictim() == -1, "LRU resetado deve estar vazio");
    std::cout << "[PASS] testLru OK" << std::endl;
}

void testFactory() {
    std::cout << "[TEST] testFactory..." << std::endl;
    std::unique_ptr<ReplacementPolicy> fifo(ReplacementPolicy::create("fifo"));
    std::unique_ptr<ReplacementPolicy> lru(ReplacementPolicy::create("lru"));
    TEST_ASSERT(fifo->name() == "fifo", "Factory deve criar FIFO");
    TEST_ASSERT(lru->name() == "lru", "Factory deve criar LRU");

    bool threw = false;
    try {
        std::unique_ptr<ReplacementPolicy> invalid(ReplacementPolicy::create("aleatoria"));
        (void)invalid;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    TEST_ASSERT(threw, "Factory deve rejeitar politica desconhecida");
    std::cout << "[PASS] testFactory OK" << std::endl;
}

int main() {
    std::cout << "=== Testes das Politicas de Substituicao ===" << std::endl;
    testFifo();
    testLru();
    testFactory();
    std::cout << "=== Todos os testes de substituicao passaram ===" << std::endl;
    return 0;
}
