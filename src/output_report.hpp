#ifndef OUTPUT_REPORT_HPP
#define OUTPUT_REPORT_HPP

#include "memory_stats.hpp"
#include "pcb.hpp"

#include <memory>
#include <ostream>
#include <string>
#include <vector>

/** Relatório por job no formato da Prática 0 (console e output.dat). */
void writeBatchReport(std::ostream& out,
                      const std::vector<std::shared_ptr<PCB>>& processes,
                      const MemoryStats& memoryStats);

void saveBatchReport(const std::string& path,
                     const std::vector<std::shared_ptr<PCB>>& processes,
                     const MemoryStats& memoryStats,
                     bool append = true);

#endif // OUTPUT_REPORT_HPP
