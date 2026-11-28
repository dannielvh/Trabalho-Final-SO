#include "src/metrics_collector.hpp"
#include "src/process_memory.hpp"
#include "loader/parser.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct CliOptions {
    SimulatorConfig config;
    std::vector<std::string> jobs;
    std::string outputCsv = "results.csv";
    std::string experiment = "manual";
    std::string workload;
    std::string tracePath = "trace.csv";
};

uint32_t parseUnsigned(const std::string& value, const std::string& option) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument("valor invalido para " + option + ": " + value);
    }
    size_t consumed = 0;
    const unsigned long parsed = std::stoul(value, &consumed, 10);
    if (consumed != value.size() || parsed > UINT32_MAX) {
        throw std::invalid_argument("valor invalido para " + option + ": " + value);
    }
    return static_cast<uint32_t>(parsed);
}

size_t parseSize(const std::string& value, const std::string& option) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument("valor invalido para " + option + ": " + value);
    }
    size_t consumed = 0;
    const unsigned long long parsed = std::stoull(value, &consumed, 10);
    if (consumed != value.size() || parsed > static_cast<unsigned long long>(std::numeric_limits<size_t>::max())) {
        throw std::invalid_argument("valor invalido para " + option + ": " + value);
    }
    return static_cast<size_t>(parsed);
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

void printHelp() {
    std::cout
        << "Uso: simulador [opcoes] [--jobs job1.txt [job2.txt ...]]\n\n"
        << "Opcoes:\n"
        << "  --cores N                 Quantidade de nucleos (padrao: 1)\n"
        << "  --sched fcfs|sjn|rr|priority\n"
        << "  --quantum N               Quantum em ciclos (padrao: 10)\n"
        << "  --preemptive | --nonpreemptive\n"
        << "  --frames N                Quadros solicitados ao backend de memoria\n"
        << "  --offset-bits N           Bits de offset, entre 1 e 8 (padrao: 8)\n"
        << "  --repl fifo|lru            Politica de substituicao solicitada\n"
        << "  --ctx-cost N              Penalidade por troca de processo\n"
        << "  --jobs ARQUIVOS...         Arquivos de jobs (padrao: tests/job1..3)\n"
        << "  --out CAMINHO              CSV consolidado (padrao: results.csv)\n"
        << "  --workload NOME            Rotulo usado nos resultados\n"
        << "  --experiment NOME          Rotulo usado nos resultados\n"
        << "  --trace CAMINHO            CSV do trace (padrao: trace.csv)\n"
        << "  --help                     Mostra esta ajuda\n";
}

CliOptions parseArguments(int argc, char* argv[]) {
    CliOptions options;
    bool jobsOptionUsed = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto takeValue = [&](const std::string& name) -> std::string {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                throw std::invalid_argument("faltou valor para " + name);
            }
            return argv[++i];
        };

        if (arg == "--help" || arg == "-h") {
            printHelp();
            std::exit(0);
        } else if (arg == "--cores") {
            options.config.numCores = parseSize(takeValue(arg), arg);
            if (options.config.numCores == 0 || options.config.numCores > 64) {
                throw std::invalid_argument("--cores deve estar entre 1 e 64");
            }
        } else if (arg == "--sched") {
            options.config.policy = Scheduler::parsePolicy(takeValue(arg));
        } else if (arg == "--quantum") {
            options.config.quantum = parseUnsigned(takeValue(arg), arg);
            if (options.config.quantum == 0) throw std::invalid_argument("--quantum deve ser positivo");
        } else if (arg == "--preemptive") {
            options.config.preemptive = true;
        } else if (arg == "--nonpreemptive") {
            options.config.preemptive = false;
        } else if (arg == "--ctx-cost") {
            options.config.ctxCost = parseUnsigned(takeValue(arg), arg);
        } else if (arg == "--frames") {
            options.config.frames = parseSize(takeValue(arg), arg);
            if (options.config.frames == 0) throw std::invalid_argument("--frames deve ser positivo");
        } else if (arg == "--offset-bits") {
            const uint32_t bits = parseUnsigned(takeValue(arg), arg);
            if (bits == 0 || bits > 8) throw std::invalid_argument("--offset-bits deve estar entre 1 e 8");
            options.config.offsetBits = static_cast<uint8_t>(bits);
        } else if (arg == "--repl") {
            options.config.replacement = lowercase(takeValue(arg));
            if (options.config.replacement != "fifo" && options.config.replacement != "lru") {
                throw std::invalid_argument("--repl aceita somente fifo ou lru");
            }
        } else if (arg == "--out") {
            options.outputCsv = takeValue(arg);
        } else if (arg == "--workload") {
            options.workload = takeValue(arg);
        } else if (arg == "--experiment") {
            options.experiment = takeValue(arg);
        } else if (arg == "--trace") {
            options.tracePath = takeValue(arg);
        } else if (arg == "--jobs") {
            jobsOptionUsed = true;
            const size_t initialSize = options.jobs.size();
            while (i + 1 < argc && argv[i + 1][0] != '-') options.jobs.emplace_back(argv[++i]);
            if (options.jobs.size() == initialSize) throw std::invalid_argument("--jobs precisa de ao menos um arquivo");
        } else if (!arg.empty() && arg[0] != '-') {
            options.jobs.push_back(arg);
        } else {
            throw std::invalid_argument("opcao desconhecida: " + arg);
        }
    }

    if (!jobsOptionUsed && options.jobs.empty()) {
        options.jobs = {"tests/job1_soma.txt", "tests/job2_vetor.txt", "tests/job3_loop.txt"};
    }
    if (options.workload.empty()) options.workload = "custom";
    return options;
}

std::vector<JobData> readJobs(const std::vector<std::string>& paths) {
    std::vector<JobData> jobs;
    jobs.reserve(paths.size());
    for (const std::string& path : paths) {
        JobData job;
        if (!JobParser::carregarArquivo(path, job)) {
            throw std::runtime_error("falha ao carregar o job: " + path);
        }
        job.id = static_cast<int>(jobs.size()) + 1;
        jobs.push_back(std::move(job));
    }
    return jobs;
}

std::unique_ptr<Simulator> runJobs(const SimulatorConfig& config, const std::vector<JobData>& jobs) {
    auto simulator = std::make_unique<Simulator>(config);
    for (size_t i = 0; i < jobs.size(); ++i) {
        const JobData& job = jobs[i];
        auto memory = std::make_shared<ProcessMemory>(ProcessMemory::DEFAULT_LOGICAL_SIZE);
        memory->loadProgram(job.instrucoes, job.variaveis);

        auto pcb = std::make_shared<PCB>(static_cast<int>(i) + 1, job.nomeArquivo);
        pcb->memoria = std::move(memory);
        pcb->prioridade = job.prioridade;
        pcb->burst = (job.burst > 0) ? job.burst
                                       : static_cast<uint32_t>(job.instrucoes.size());
        pcb->instanteChegada = 0;
        simulator->addProcess(std::move(pcb));
    }
    simulator->run();
    return simulator;
}

std::string makeRunId() {
    const auto now = std::chrono::high_resolution_clock::now().time_since_epoch();
    return "run-" + std::to_string(
        std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

void printSummary(const SimulationMetrics& metrics, const SimulatorConfig& config) {
    std::cout << "Jobs concluidos: " << metrics.jobsCompleted << '/' << metrics.jobsTotal
              << " | ciclos totais: " << metrics.totalCycles
              << " | CPU: " << metrics.cpuCycles
              << " | troca de contexto: " << metrics.contextSwitchCycles << '\n'
              << std::fixed << std::setprecision(6)
              << "Throughput: " << metrics.throughput << " jobs/ciclo"
              << " | retorno medio: " << metrics.averageTurnaround
              << " | espera media: " << metrics.averageWaiting
              << " | resposta media: " << metrics.averageResponse << '\n';
    for (const auto& core : metrics.cores) {
        std::cout << "Core " << core.coreId << ": ocupados=" << core.busyCycles
                  << " troca=" << core.contextSwitchCycles
                  << " utilizacao=" << core.utilization
                  << " eficiencia=" << core.efficiency << '\n';
    }
    if (config.frames > 0 || config.offsetBits != 8 || config.replacement != "fifo") {
        std::cout << "Aviso: --frames/--offset-bits/--repl foram registrados, mas o backend de "
                     "paginacao e substituicao ainda nao esta integrado.\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--capabilities") {
        std::cout << "paging=0\nreplacement=0\nlogical_size=256\n";
        return 0;
    }

    try {
        CliOptions options = parseArguments(argc, argv);
        const std::vector<JobData> jobs = readJobs(options.jobs);
        const std::string runId = makeRunId();

        auto simulator = runJobs(options.config, jobs);
        const SimulationMetrics metrics = MetricsCollector::collect(*simulator);

        SimulatorConfig baselineConfig = options.config;
        baselineConfig.numCores = 1;
        baselineConfig.policy = SchedPolicy::FCFS;
        baselineConfig.preemptive = false;
        baselineConfig.ctxCost = 0;
        auto baselineSimulator = runJobs(baselineConfig, jobs);
        const SimulationMetrics baseline = MetricsCollector::collect(*baselineSimulator);

        std::string notes;
        if (options.config.frames > 0 || options.config.offsetBits != 8 ||
            options.config.replacement != "fifo") {
            notes = "configuracao de memoria registrada; backend paginado pendente de integracao";
        }

        MetricsCollector::writeLog("log/" + runId + ".log", runId, options.experiment,
                                   options.workload, options.config, metrics, baseline);
        MetricsCollector::writeTrace(options.tracePath, *simulator);
        MetricsCollector::appendCsv(options.outputCsv, runId, options.experiment,
                                    options.workload, options.config, metrics,
                                    baseline, "completed", notes);

        std::cout << "Simulador RISC 16-bits | " << runId << '\n'
                  << "Nucleos: " << options.config.numCores
                  << " | politica: " << Scheduler::policyToString(options.config.policy)
                  << " | modo: " << (options.config.preemptive ? "preemptivo" : "nao-preemptivo")
                  << " | quantum: " << options.config.quantum
                  << " | custo de troca: " << options.config.ctxCost << '\n';
        printSummary(metrics, options.config);
        std::cout << "CSV: " << options.outputCsv
                  << " | log: log/" << runId << ".log"
                  << " | trace: " << options.tracePath << '\n';
        return metrics.jobsCompleted == metrics.jobsTotal ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "Erro: " << error.what() << '\n';
        std::cerr << "Use --help para ver as opcoes.\n";
        return 2;
    }
}
