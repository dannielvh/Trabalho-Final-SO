#include "output_report.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace {

void printHex4(std::ostream& out, uint16_t value) {
    out << "0x" << std::hex << std::uppercase
        << std::setw(4) << std::setfill('0') << value
        << std::dec << std::setfill(' ');
}

} // namespace

void writeBatchReport(std::ostream& out,
                      const std::vector<std::shared_ptr<PCB>>& processes,
                      const MemoryStats& memoryStats) {
    out << "===================================================\n"
        << "[SIMULADOR RISC 16-BITS] - EXECUCAO EM LOTE\n"
        << "===================================================\n";

    for (const auto& pcb : processes) {
        if (!pcb) continue;

        ProcessMemoryStats stats;
        const auto found = memoryStats.perProcess.find(pcb->pid);
        if (found != memoryStats.perProcess.end()) stats = found->second;
        const uint64_t ramAccesses = stats.hits + stats.faults;

        out << "Carregando Job " << pcb->pid << ": " << pcb->nome << "...\n";
        if (pcb->halted) {
            const uint16_t haltAddress = (pcb->contexto.PC > 0)
                ? static_cast<uint16_t>(pcb->contexto.PC - 1) : 0;
            out << "Execucao finalizada (HALT encontrado no PC ";
            printHex4(out, haltAddress);
            out << ").\n";
        } else {
            out << "Execucao interrompida sem HALT.\n";
        }

        out << "\n-- ESTADO DA CPU --\n";
        out << "PC: ";
        printHex4(out, pcb->contexto.PC);
        out << "           IR: ";
        printHex4(out, pcb->contexto.IR);
        out << "\nRegistradores Gerais:\n";
        for (size_t i = 0; i < pcb->contexto.R.size(); ++i) {
            if (i > 0 && i % 4 == 0) out << '\n';
            out << "R" << i << ": ";
            printHex4(out, pcb->contexto.R[i]);
            out << "    ";
        }
        out << "\n\n-- ESTATISTICAS DO JOB --\n";
        out << "Instrucoes Executadas: " << pcb->instrucoesExecutadas << '\n';
        out << "Acessos a Memoria (RAM): " << ramAccesses << '\n';
        out << "Acessos ao Disco (I/O): " << stats.faults << '\n';
        out << "Faltas de Pagina: " << stats.faults << '\n';
        out << "CLOCK TOTAL DESTE JOB: " << pcb->tempoCPU << " ciclos\n";
        out << "===================================================\n\n";
    }
}

void saveBatchReport(const std::string& path,
                     const std::vector<std::shared_ptr<PCB>>& processes,
                     const MemoryStats& memoryStats,
                     bool append) {
    std::ofstream out(path, append ? std::ios::app : std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Nao foi possivel abrir o relatorio: " + path);
    }
    writeBatchReport(out, processes, memoryStats);
}
