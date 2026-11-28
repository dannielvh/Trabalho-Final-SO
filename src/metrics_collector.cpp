#include "metrics_collector.hpp"

#include <cerrno>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace {

int makeDirectory(const std::string& path) {
#ifdef _WIN32
    return _mkdir(path.c_str());
#else
    return mkdir(path.c_str(), 0755);
#endif
}

void ensureDirectory(const std::string& path) {
    if (path.empty()) return;
    std::string current;
    for (size_t i = 0; i < path.size(); ++i) {
        current += path[i];
        if (path[i] != '/' && path[i] != '\\') continue;
        if (current.size() == 1) continue; // raiz POSIX
        if (current.size() == 3 && current[1] == ':') {
            makeDirectory(current); // raiz de unidade Windows
            continue;
        }
        if (makeDirectory(current) != 0 && errno != EEXIST) {
            throw std::runtime_error("Nao foi possivel criar o diretorio: " + current);
        }
    }
    if (makeDirectory(current) != 0 && errno != EEXIST) {
        throw std::runtime_error("Nao foi possivel criar o diretorio: " + current);
    }
}

void ensureParentDirectory(const std::string& path) {
    const size_t separator = path.find_last_of("/\\");
    if (separator != std::string::npos) ensureDirectory(path.substr(0, separator));
}

std::string csvEscape(const std::string& value) {
    std::string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') escaped += "\"\"";
        else escaped += ch;
    }
    escaped += '"';
    return escaped;
}

double ratio(uint64_t numerator, uint64_t denominator) {
    return denominator == 0 ? 0.0 : static_cast<double>(numerator) / denominator;
}

void writeCsvHeader(std::ostream& out) {
    out << "run_id,experiment,workload,cores,scheduler,preemptive,quantum,ctx_cost,"
           "frames,offset_bits,replacement,memory_backend,jobs_total,jobs_completed,"
           "total_cycles,cpu_cycles,context_switch_cycles,page_faults,page_hits,"
           "page_fault_rate,page_replacements,throughput_jobs_per_cycle,"
           "avg_turnaround_cycles,avg_waiting_cycles,avg_response_cycles,"
           "avg_core_utilization,avg_core_efficiency,baseline_cycles,baseline_cpu_cycles,"
           "baseline_context_switch_cycles,baseline_page_faults,baseline_page_hits,"
           "baseline_page_fault_rate,baseline_page_replacements,"
           "baseline_throughput_jobs_per_cycle,"
           "baseline_avg_turnaround_cycles,baseline_avg_waiting_cycles,"
           "baseline_avg_response_cycles,baseline_avg_core_utilization,"
           "baseline_avg_core_efficiency,speedup_vs_baseline,parallel_efficiency,"
           "status,notes\n";
}

void writeProcessLog(std::ostream& out, const ProcessRunMetrics& p) {
    out << "  PID " << p.pid << " | " << p.job
        << " | prioridade=" << p.priority << " | burst=" << p.burst
        << " | chegada=" << p.arrival << " | primeira_execucao=";
    if (p.firstExecution == UINT32_MAX) out << "sem_execucao";
    else out << p.firstExecution;
    out << " | termino=" << p.finish << " | cpu=" << p.cpuCycles
        << " | trocas=" << p.contextSwitches
        << " | retorno=" << p.turnaround << " | espera=" << p.waiting
        << " | resposta=" << p.response
        << " | faltas=" << p.pageFaults << " | hits=" << p.pageHits
        << " | estado=" << (p.completed ? "terminado" : "incompleto") << '\n';
}

} // namespace

SimulationMetrics MetricsCollector::collect(const Simulator& simulator) {
    SimulationMetrics result;
    result.jobsTotal = static_cast<uint32_t>(simulator.getProcesses().size());
    result.totalCycles = simulator.getClockGlobal();

    uint64_t turnaroundSum = 0;
    uint64_t waitingSum = 0;
    uint64_t responseSum = 0;

    for (const auto& pcb : simulator.getProcesses()) {
        if (!pcb) continue;
        ProcessRunMetrics process;
        process.pid = pcb->pid;
        process.job = pcb->nome;
        process.priority = pcb->prioridade;
        process.burst = pcb->burst;
        process.arrival = pcb->instanteChegada;
        process.finish = pcb->instanteTermino;
        process.cpuCycles = pcb->tempoCPU;
        process.contextSwitches = pcb->numTrocas;
        process.completed = pcb->estado == ProcessState::TERMINADO;
        process.firstExecution = pcb->instantePrimeiraExecucao < 0
            ? UINT32_MAX : static_cast<uint32_t>(pcb->instantePrimeiraExecucao);
        process.turnaround = process.completed ? pcb->getTempoRetorno() : 0;
        process.waiting = process.completed ? pcb->getTempoEspera() : 0;
        process.response = process.firstExecution == UINT32_MAX
            ? 0 : pcb->getTempoResposta();

        if (process.completed) {
            ++result.jobsCompleted;
            turnaroundSum += process.turnaround;
            waitingSum += process.waiting;
            responseSum += process.response;
        }
        result.cpuCycles += process.cpuCycles;
        result.processes.push_back(std::move(process));
    }

    result.contextSwitchCycles = simulator.getTotalCiclosTroca();
    result.throughput = ratio(result.jobsCompleted, result.totalCycles);
    if (result.jobsCompleted > 0) {
        result.averageTurnaround = ratio(turnaroundSum, result.jobsCompleted);
        result.averageWaiting = ratio(waitingSum, result.jobsCompleted);
        result.averageResponse = ratio(responseSum, result.jobsCompleted);
    }

    const auto& cores = simulator.getCores();
    for (const Core& core : cores) {
        CoreRunMetrics item;
        item.coreId = core.getId();
        item.busyCycles = core.getCiclosOcupados();
        item.contextSwitchCycles = core.getCiclosTroca();
        item.utilization = ratio(item.busyCycles, result.totalCycles);
        item.efficiency = ratio(item.busyCycles,
                                static_cast<uint64_t>(item.busyCycles) + item.contextSwitchCycles);
        result.averageCoreUtilization += item.utilization;
        result.averageCoreEfficiency += item.efficiency;
        result.cores.push_back(item);
    }
    if (!result.cores.empty()) {
        result.averageCoreUtilization /= result.cores.size();
        result.averageCoreEfficiency /= result.cores.size();
    }
    return result;
}

void MetricsCollector::appendCsv(const std::string& path,
                                 const std::string& runId,
                                 const std::string& experiment,
                                 const std::string& workload,
                                 const SimulatorConfig& config,
                                 const SimulationMetrics& metrics,
                                 const SimulationMetrics& baseline,
                                 const std::string& status,
                                 const std::string& notes) {
    ensureParentDirectory(path);
    std::ifstream existing(path, std::ios::binary);
    const bool writeHeader = !existing || existing.peek() == std::ifstream::traits_type::eof();
    existing.close();
    std::ofstream out(path, std::ios::app);
    if (!out) throw std::runtime_error("Nao foi possivel abrir o CSV de resultados: " + path);
    if (writeHeader) writeCsvHeader(out);

    const double speedup = ratio(baseline.totalCycles, metrics.totalCycles);
    const double parallelEfficiency = config.numCores == 0 ? 0.0 : speedup / config.numCores;
    out << csvEscape(runId) << ',' << csvEscape(experiment) << ',' << csvEscape(workload) << ','
        << config.numCores << ',' << csvEscape(Scheduler::policyToString(config.policy)) << ','
        << (config.preemptive ? "true" : "false") << ',' << config.quantum << ',' << config.ctxCost << ','
        << config.frames << ',' << static_cast<unsigned>(config.offsetBits) << ','
        << csvEscape(config.replacement) << ',' << csvEscape("paged_global") << ','
        << metrics.jobsTotal << ',' << metrics.jobsCompleted << ','
        << metrics.totalCycles << ',' << metrics.cpuCycles << ',' << metrics.contextSwitchCycles << ','
        << metrics.pageFaults << ',' << metrics.pageHits << ','
        << std::fixed << std::setprecision(6) << metrics.pageFaultRate << ','
        << metrics.pageReplacements << ',' << metrics.throughput << ','
        << metrics.averageTurnaround << ',' << metrics.averageWaiting << ',' << metrics.averageResponse << ','
        << metrics.averageCoreUtilization << ',' << metrics.averageCoreEfficiency << ','
        << baseline.totalCycles << ',' << baseline.cpuCycles << ','
        << baseline.contextSwitchCycles << ','
        << baseline.pageFaults << ',' << baseline.pageHits << ','
        << baseline.pageFaultRate << ',' << baseline.pageReplacements << ','
        << baseline.throughput << ','
        << baseline.averageTurnaround << ',' << baseline.averageWaiting << ','
        << baseline.averageResponse << ',' << baseline.averageCoreUtilization << ','
        << baseline.averageCoreEfficiency << ',' << speedup << ','
        << parallelEfficiency << ',' << csvEscape(status) << ',' << csvEscape(notes) << '\n';
}

void MetricsCollector::writeLog(const std::string& path,
                                const std::string& runId,
                                const std::string& experiment,
                                const std::string& workload,
                                const SimulatorConfig& config,
                                const SimulationMetrics& metrics,
                                const SimulationMetrics& baseline) {
    ensureParentDirectory(path);
    std::ofstream out(path, std::ios::trunc);
    if (!out) throw std::runtime_error("Nao foi possivel gravar o log da execucao: " + path);

    out << "Simulador RISC multicore - execucao " << runId << '\n'
        << "Experimento: " << experiment << " | workload: " << workload << '\n'
        << "Configuracao: cores=" << config.numCores
        << " scheduler=" << Scheduler::policyToString(config.policy)
        << " modo=" << (config.preemptive ? "preemptivo" : "nao-preemptivo")
        << " quantum=" << config.quantum << " ctx_cost=" << config.ctxCost
        << " frames=" << config.frames
        << " offset_bits=" << static_cast<unsigned>(config.offsetBits)
        << " replacement=" << config.replacement << '\n'
        << "Backend de memoria: paginacao global com " << config.replacement
        << " (faltas de pagina custam 50 ciclos).\n\n"
        << "Resumo: jobs=" << metrics.jobsCompleted << '/' << metrics.jobsTotal
        << " ciclos=" << metrics.totalCycles << " cpu=" << metrics.cpuCycles
        << " troca=" << metrics.contextSwitchCycles
        << " faltas=" << metrics.pageFaults << " hits=" << metrics.pageHits
        << " substituicoes=" << metrics.pageReplacements
        << " taxa_faltas=" << std::fixed << std::setprecision(6) << metrics.pageFaultRate
        << " throughput=" << metrics.throughput
        << " jobs/ciclo\n"
        << "Medias: retorno=" << metrics.averageTurnaround
        << " espera=" << metrics.averageWaiting << " resposta=" << metrics.averageResponse
        << " utilizacao_por_core=" << metrics.averageCoreUtilization
        << " eficiencia_por_core=" << metrics.averageCoreEfficiency << '\n'
        << "Baseline (1 core, FCFS, nao-preemptivo): ciclos=" << baseline.totalCycles
        << " faltas=" << baseline.pageFaults
        << " throughput=" << baseline.throughput << " jobs/ciclo\n\n"
        << "Nucleos:\n";
    for (const auto& core : metrics.cores) {
        out << "  Core " << core.coreId << " | ocupados=" << core.busyCycles
            << " | troca=" << core.contextSwitchCycles
            << " | utilizacao=" << core.utilization
            << " | eficiencia=" << core.efficiency << '\n';
    }
    out << "Processos:\n";
    for (const auto& process : metrics.processes) writeProcessLog(out, process);
}

void MetricsCollector::writeTrace(const std::string& path, const Simulator& simulator) {
    ensureParentDirectory(path);
    std::ofstream out(path, std::ios::trunc);
    if (!out) throw std::runtime_error("Nao foi possivel gravar o trace: " + path);

    std::vector<TraceEvent> merged;
    std::unordered_map<int, size_t> lastEventByCore;
    for (const TraceEvent& event : simulator.getTrace()) {
        const auto found = lastEventByCore.find(event.coreId);
        if (found != lastEventByCore.end()) {
            TraceEvent& previous = merged[found->second];
            if (previous.pid == event.pid && previous.jobName == event.jobName &&
                previous.endCycle == event.startCycle) {
                previous.endCycle = event.endCycle;
                continue;
            }
        }
        merged.push_back(event);
        lastEventByCore[event.coreId] = merged.size() - 1;
    }

    out << "start_cycle,end_cycle,duration_cycles,core_id,pid,job\n";
    for (const TraceEvent& event : merged) {
        out << event.startCycle << ',' << event.endCycle << ','
            << (event.endCycle - event.startCycle) << ',' << event.coreId << ','
            << event.pid << ',' << csvEscape(event.jobName) << '\n';
    }
}
