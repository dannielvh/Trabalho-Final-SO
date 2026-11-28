#include "../src/scheduler.hpp"

#include <iostream>
#include <memory>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FALHA] " << __FILE__ << ":" << __LINE__ << " - " << msg << std::endl; \
            std::exit(1); \
        } \
    } while(0)

namespace {

std::shared_ptr<PCB> makePcb(int pid, uint32_t burst, int priority, uint32_t arrival) {
    auto pcb = std::make_shared<PCB>(pid, "job" + std::to_string(pid));
    pcb->burst = burst;
    pcb->prioridade = priority;
    pcb->instanteChegada = arrival;
    return pcb;
}

} // namespace

void testFcfsRrOrdem() {
    std::cout << "[TEST] testFcfsRrOrdem..." << std::endl;
    Scheduler fcfs(SchedPolicy::FCFS);
    auto p1 = makePcb(1, 5, 0, 0);
    auto p2 = makePcb(2, 2, 0, 1);
    auto p3 = makePcb(3, 8, 0, 2);
    fcfs.add(p1);
    fcfs.add(p2);
    fcfs.add(p3);
    TEST_ASSERT(fcfs.size() == 3, "Fila deve conter 3 processos");
    TEST_ASSERT(fcfs.pickNext(0, 0) == p1, "FCFS deve retornar p1");
    TEST_ASSERT(fcfs.pickNext(0, 1) == p2, "FCFS deve retornar p2");
    TEST_ASSERT(fcfs.pickNext(0, 2) == p3, "FCFS deve retornar p3");
    TEST_ASSERT(fcfs.empty(), "Fila deve esvaziar");

    Scheduler rr(SchedPolicy::RR);
    rr.add(p1);
    rr.add(p2);
    TEST_ASSERT(rr.pickNext(0, 0) == p1, "RR deve retirar da frente");
    rr.onQuantumExpired(p1, 4);
    TEST_ASSERT(rr.size() == 2, "RR deve reinserir processo preemptado");
    TEST_ASSERT(rr.pickNext(0, 4) == p2, "RR deve atender o proximo");
    TEST_ASSERT(rr.pickNext(0, 5) == p1, "RR deve voltar ao preemptado");
    std::cout << "[PASS] testFcfsRrOrdem OK" << std::endl;
}

void testSjnMenorBurst() {
    std::cout << "[TEST] testSjnMenorBurst..." << std::endl;
    Scheduler sjn(SchedPolicy::SJN);
    auto p1 = makePcb(1, 5, 0, 0);
    auto p2 = makePcb(2, 2, 0, 1);
    auto p3 = makePcb(3, 8, 0, 2);
    sjn.add(p1);
    sjn.add(p2);
    sjn.add(p3);
    TEST_ASSERT(sjn.pickNext(0, 0) == p2, "SJN deve escolher menor burst");
    TEST_ASSERT(sjn.pickNext(0, 1) == p1, "SJN deve escolher o segundo menor burst");
    TEST_ASSERT(sjn.pickNext(0, 2) == p3, "SJN deve deixar o maior burst por ultimo");

    Scheduler tie(SchedPolicy::SJN);
    auto a = makePcb(10, 3, 0, 5);
    auto b = makePcb(11, 3, 0, 2);
    tie.add(a);
    tie.add(b);
    TEST_ASSERT(tie.pickNext(0, 0) == b, "Empate de burst deve favorecer menor chegada");
    std::cout << "[PASS] testSjnMenorBurst OK" << std::endl;
}

void testPrioridade() {
    std::cout << "[TEST] testPrioridade..." << std::endl;
    Scheduler priority(SchedPolicy::PRIORIDADE);
    auto p1 = makePcb(1, 5, 1, 0);
    auto p2 = makePcb(2, 2, 5, 1);
    auto p3 = makePcb(3, 8, 3, 2);
    priority.add(p1);
    priority.add(p2);
    priority.add(p3);
    TEST_ASSERT(priority.pickNext(0, 0) == p2, "Prioridade deve escolher maior valor");
    TEST_ASSERT(priority.pickNext(0, 1) == p3, "Prioridade deve escolher o segundo maior");
    TEST_ASSERT(priority.pickNext(0, 2) == p1, "Prioridade deve deixar o menor por ultimo");

    Scheduler tie(SchedPolicy::PRIORIDADE);
    auto a = makePcb(10, 2, 4, 5);
    auto b = makePcb(11, 2, 4, 2);
    tie.add(a);
    tie.add(b);
    TEST_ASSERT(tie.pickNext(0, 0) == b, "Empate de prioridade deve favorecer menor chegada");
    std::cout << "[PASS] testPrioridade OK" << std::endl;
}

void testMultiplosNucleosEUtilitarios() {
    std::cout << "[TEST] testMultiplosNucleosEUtilitarios..." << std::endl;
    Scheduler scheduler(SchedPolicy::FCFS);
    auto p1 = makePcb(1, 5, 0, 0);
    auto p2 = makePcb(2, 2, 0, 0);
    scheduler.add(p1);
    scheduler.add(p2);
    TEST_ASSERT(scheduler.pickNext(0, 0) == p1, "Core 0 deve receber p1");
    TEST_ASSERT(scheduler.pickNext(1, 0) == p2, "Core 1 deve receber p2");
    TEST_ASSERT(scheduler.empty(), "Fila global deve esvaziar");

    TEST_ASSERT(Scheduler::parsePolicy("fcfs") == SchedPolicy::FCFS, "parsePolicy fcfs");
    TEST_ASSERT(Scheduler::parsePolicy("sjn") == SchedPolicy::SJN, "parsePolicy sjn");
    TEST_ASSERT(Scheduler::parsePolicy("rr") == SchedPolicy::RR, "parsePolicy rr");
    TEST_ASSERT(Scheduler::parsePolicy("priority") == SchedPolicy::PRIORIDADE, "parsePolicy priority");
    TEST_ASSERT(Scheduler::policyToString(SchedPolicy::PRIORIDADE) == "Prioridade", "policyToString");
    std::cout << "[PASS] testMultiplosNucleosEUtilitarios OK" << std::endl;
}

int main() {
    std::cout << "=== Testes do Escalonador ===" << std::endl;
    testFcfsRrOrdem();
    testSjnMenorBurst();
    testPrioridade();
    testMultiplosNucleosEUtilitarios();
    std::cout << "=== Todos os testes do escalonador passaram ===" << std::endl;
    return 0;
}
