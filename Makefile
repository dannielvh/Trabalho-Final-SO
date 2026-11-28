# ==============================================================================
# Makefile - Simulador de Sistema Operacional & CPU RISC 16-bits (Multicore)
# Integração Multicore: Cores, PCB, IMemory, Scheduler e Simulator
# ==============================================================================

# Compilador e Flags
CXX       := g++
CXXFLAGS  := -std=c++17 -Wall -Wextra -Wpedantic -O2 -I. -Isrc
LDFLAGS   :=

# Diretórios
SRC_DIR     := src
CPU_DIR     := $(SRC_DIR)/cpu
REG_DIR     := $(CPU_DIR)/registers
ULA_DIR     := $(CPU_DIR)/ula
CONTROL_DIR := $(CPU_DIR)/control
LOADER_DIR  := loader
TESTS_DIR   := src/cpu/test
BUILD_DIR   := build

# Executável principal
TARGET    := simulador

# Fontes dos módulos (excluindo main.cpp, sem so.* legado)
COMMON_SRCS := \
    $(SRC_DIR)/metrics_collector.cpp \
    $(SRC_DIR)/process_memory.cpp \
    $(SRC_DIR)/physical_memory.cpp \
    $(SRC_DIR)/replacement_policy.cpp \
    $(SRC_DIR)/fifo_policy.cpp \
    $(SRC_DIR)/lru_policy.cpp \
    $(SRC_DIR)/memory_system.cpp \
    $(SRC_DIR)/mmu.cpp \
    $(SRC_DIR)/output_report.cpp \
    $(SRC_DIR)/core.cpp \
    $(SRC_DIR)/scheduler.cpp \
    $(SRC_DIR)/simulator.cpp \
    $(SRC_DIR)/memory.cpp \
    $(CONTROL_DIR)/control_unit.cpp \
    $(CPU_DIR)/cpu.cpp \
    $(REG_DIR)/register_bank.cpp \
    $(REG_DIR)/register_table.cpp \
    $(ULA_DIR)/ula.cpp \
    $(LOADER_DIR)/batch_manager.cpp \
    $(LOADER_DIR)/clock_core.cpp \
    $(LOADER_DIR)/metrics.cpp \
    $(LOADER_DIR)/parser.cpp \
    $(LOADER_DIR)/ram_loader.cpp \
    $(LOADER_DIR)/reporter.cpp

# Objetos correspondentes em build/
COMMON_OBJS := $(patsubst %.cpp, $(BUILD_DIR)/%.o, $(COMMON_SRCS))
MAIN_OBJ    := $(BUILD_DIR)/main.o

# Objetos específicos para testes
TEST_ULA_BIN       := $(BUILD_DIR)/test_ula
TEST_REG_BIN       := $(BUILD_DIR)/test_registers
TEST_CPU_BIN       := $(BUILD_DIR)/test_cpu
TEST_CONTROL_BIN   := $(BUILD_DIR)/test_control_unit
TEST_MEM_BIN       := $(BUILD_DIR)/test_memoria
TEST_CPU_MEM_BIN   := $(BUILD_DIR)/test_cpu_memoria
TEST_CORE_BIN      := $(BUILD_DIR)/test_core
TEST_CONTEXT_BIN   := $(BUILD_DIR)/test_context
TEST_REGRESSAO_BIN := $(BUILD_DIR)/test_regressao
TEST_SCHEDULER_BIN := $(BUILD_DIR)/test_scheduler
TEST_MMU_BIN       := $(BUILD_DIR)/test_mmu
TEST_REPLACEMENT_BIN := $(BUILD_DIR)/test_replacement

.PHONY: all run test test_ula test_registers test_cpu test_control_unit test_memoria test_cpu_memoria test_core test_context test_regressao test_scheduler test_mmu test_replacement generate_workloads experiments plots clean help

# Target padrão
all: $(TARGET)

# ------------------------------------------------------------------------------
# Regra de Ligação do Executável Principal
# ------------------------------------------------------------------------------
$(TARGET): $(MAIN_OBJ) $(COMMON_OBJS)
	@echo "==> Ligando executável: $@"
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "==> Compilação concluída com sucesso: ./$(TARGET)"

# ------------------------------------------------------------------------------
# Regra Genérica para Objetos C++ (.cpp -> .o)
# ------------------------------------------------------------------------------
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "==> Compilando: $<"
	$(CXX) $(CXXFLAGS) -c $< -o $@

# ------------------------------------------------------------------------------
# Execução do Simulador (lote padrão com 1 núcleo, FCFS, não-preemptivo)
# ------------------------------------------------------------------------------
run: $(TARGET)
	@echo "==> Executando $(TARGET)..."
	@./$(TARGET)

generate_workloads:
	python3 workloads/generate_workloads.py

experiments: $(TARGET)
	python3 tools/run_experiments.py
	python3 tools/plots.py --input results.csv --output figs

plots:
	python3 tools/plots.py --input results.csv --output figs

# ------------------------------------------------------------------------------
# Testes Automatizados (suítes unitárias e integração)
# ------------------------------------------------------------------------------
$(TEST_ULA_BIN): $(BUILD_DIR)/$(TESTS_DIR)/test_ula.o $(BUILD_DIR)/$(ULA_DIR)/ula.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_REG_BIN): $(BUILD_DIR)/$(TESTS_DIR)/test_registers.o $(BUILD_DIR)/$(REG_DIR)/register_bank.o $(BUILD_DIR)/$(REG_DIR)/register_table.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_CPU_BIN): $(BUILD_DIR)/$(TESTS_DIR)/test_cpu_integration.o $(COMMON_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_CONTROL_BIN): $(BUILD_DIR)/$(TESTS_DIR)/test_control_unit.o \
                      $(BUILD_DIR)/$(CONTROL_DIR)/control_unit.o \
                      $(BUILD_DIR)/$(SRC_DIR)/process_memory.o \
                      $(BUILD_DIR)/$(SRC_DIR)/memory.o \
                      $(BUILD_DIR)/$(REG_DIR)/register_bank.o \
                      $(BUILD_DIR)/$(ULA_DIR)/ula.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_MEM_BIN): $(BUILD_DIR)/tests/teste_memoria.o $(BUILD_DIR)/$(SRC_DIR)/memory.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_CPU_MEM_BIN): $(BUILD_DIR)/tests/teste_cpu_memoria.o \
                      $(BUILD_DIR)/$(SRC_DIR)/process_memory.o \
                      $(BUILD_DIR)/$(SRC_DIR)/memory.o \
                      $(BUILD_DIR)/$(CPU_DIR)/cpu.o \
                      $(BUILD_DIR)/$(CONTROL_DIR)/control_unit.o \
                      $(BUILD_DIR)/$(REG_DIR)/register_bank.o \
                      $(BUILD_DIR)/$(REG_DIR)/register_table.o \
                      $(BUILD_DIR)/$(ULA_DIR)/ula.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_CORE_BIN): $(BUILD_DIR)/tests/test_core.o \
                   $(BUILD_DIR)/$(SRC_DIR)/core.o \
                   $(BUILD_DIR)/$(SRC_DIR)/process_memory.o \
                   $(BUILD_DIR)/$(CPU_DIR)/cpu.o \
                   $(BUILD_DIR)/$(CONTROL_DIR)/control_unit.o \
                   $(BUILD_DIR)/$(REG_DIR)/register_bank.o \
                   $(BUILD_DIR)/$(REG_DIR)/register_table.o \
                   $(BUILD_DIR)/$(ULA_DIR)/ula.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_CONTEXT_BIN): $(BUILD_DIR)/tests/test_context.o \
                      $(BUILD_DIR)/$(SRC_DIR)/simulator.o \
                      $(BUILD_DIR)/$(SRC_DIR)/scheduler.o \
                      $(BUILD_DIR)/$(SRC_DIR)/core.o \
                      $(BUILD_DIR)/$(SRC_DIR)/process_memory.o \
                      $(BUILD_DIR)/$(CPU_DIR)/cpu.o \
                      $(BUILD_DIR)/$(CONTROL_DIR)/control_unit.o \
                      $(BUILD_DIR)/$(REG_DIR)/register_bank.o \
                      $(BUILD_DIR)/$(REG_DIR)/register_table.o \
                      $(BUILD_DIR)/$(ULA_DIR)/ula.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_REGRESSAO_BIN): $(BUILD_DIR)/tests/test_regressao.o \
                        $(BUILD_DIR)/$(SRC_DIR)/simulator.o \
                        $(BUILD_DIR)/$(SRC_DIR)/scheduler.o \
                        $(BUILD_DIR)/$(SRC_DIR)/core.o \
                        $(BUILD_DIR)/$(SRC_DIR)/process_memory.o \
                        $(BUILD_DIR)/$(CPU_DIR)/cpu.o \
                        $(BUILD_DIR)/$(CONTROL_DIR)/control_unit.o \
                        $(BUILD_DIR)/$(REG_DIR)/register_bank.o \
                        $(BUILD_DIR)/$(REG_DIR)/register_table.o \
                        $(BUILD_DIR)/$(ULA_DIR)/ula.o \
                        $(BUILD_DIR)/$(LOADER_DIR)/parser.o \
                        $(BUILD_DIR)/$(LOADER_DIR)/clock_core.o \
                        $(BUILD_DIR)/$(LOADER_DIR)/metrics.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_SCHEDULER_BIN): $(BUILD_DIR)/tests/test_scheduler.o \
                       $(BUILD_DIR)/$(SRC_DIR)/scheduler.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_MMU_BIN): $(BUILD_DIR)/tests/test_mmu.o \
                 $(BUILD_DIR)/$(SRC_DIR)/memory_system.o \
                 $(BUILD_DIR)/$(SRC_DIR)/physical_memory.o \
                 $(BUILD_DIR)/$(SRC_DIR)/replacement_policy.o \
                 $(BUILD_DIR)/$(SRC_DIR)/fifo_policy.o \
                 $(BUILD_DIR)/$(SRC_DIR)/lru_policy.o \
                 $(BUILD_DIR)/$(SRC_DIR)/mmu.o \
                 $(BUILD_DIR)/$(SRC_DIR)/process_memory.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_REPLACEMENT_BIN): $(BUILD_DIR)/tests/test_replacement.o \
                         $(BUILD_DIR)/$(SRC_DIR)/replacement_policy.o \
                         $(BUILD_DIR)/$(SRC_DIR)/fifo_policy.o \
                         $(BUILD_DIR)/$(SRC_DIR)/lru_policy.o
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_ula: $(TEST_ULA_BIN)
	@echo ""
	@echo "--- Executando Testes da ULA ---"
	@./$(TEST_ULA_BIN)

test_registers: $(TEST_REG_BIN)
	@echo ""
	@echo "--- Executando Testes dos Registradores ---"
	@./$(TEST_REG_BIN)

test_cpu: $(TEST_CPU_BIN)
	@echo ""
	@echo "--- Executando Teste de Integração da CPU ---"
	@./$(TEST_CPU_BIN)

test_control_unit: $(TEST_CONTROL_BIN)
	@echo ""
	@echo "--- Executando Testes da Unidade de Controle ---"
	@./$(TEST_CONTROL_BIN)

test_memoria: $(TEST_MEM_BIN)
	@echo ""
	@echo "--- Executando Testes de Memoria ---"
	@./$(TEST_MEM_BIN)

test_cpu_memoria: $(TEST_CPU_MEM_BIN)
	@echo ""
	@echo "--- Executando Testes CPU + Memoria ---"
	@./$(TEST_CPU_MEM_BIN)

test_core: $(TEST_CORE_BIN)
	@echo ""
	@echo "--- Executando Testes do Core (Integrante A) ---"
	@./$(TEST_CORE_BIN)

test_context: $(TEST_CONTEXT_BIN)
	@echo ""
	@echo "--- Executando Testes de Contexto e Preempção (Integrante A) ---"
	@./$(TEST_CONTEXT_BIN)

test_regressao: $(TEST_REGRESSAO_BIN)
	@echo ""
	@echo "--- Executando Teste de Regressão do Baseline (Integrante A) ---"
	@./$(TEST_REGRESSAO_BIN)

test_scheduler: $(TEST_SCHEDULER_BIN)
	@echo ""
	@echo "--- Executando Testes do Escalonador (Integrante C) ---"
	@./$(TEST_SCHEDULER_BIN)

test_mmu: $(TEST_MMU_BIN)
	@echo ""
	@echo "--- Executando Testes da MMU e Memória Paginada (Integrante B) ---"
	@./$(TEST_MMU_BIN)

test_replacement: $(TEST_REPLACEMENT_BIN)
	@echo ""
	@echo "--- Executando Testes das Políticas de Substituição (Integrante B) ---"
	@./$(TEST_REPLACEMENT_BIN)

# Executa todos os testes
test: test_registers test_ula test_control_unit test_cpu test_memoria test_cpu_memoria test_core test_context test_regressao test_scheduler test_mmu test_replacement
	@echo ""
	@echo "=========================================="
	@echo "  TODOS OS TESTES PASSARAM COM SUCESSO!   "
	@echo "=========================================="

# ------------------------------------------------------------------------------
# Limpeza
# ------------------------------------------------------------------------------
clean:
	@echo "==> Limpando arquivos de build..."
	rm -rf $(BUILD_DIR) $(TARGET) output.dat results.csv trace.csv log figs
	@echo "==> Limpeza concluída."

# ------------------------------------------------------------------------------
# Ajuda
# ------------------------------------------------------------------------------
help:
	@echo "Comandos disponíveis no Makefile:"
	@echo "  make                - Compila o simulador multicore"
	@echo "  make run            - Compila e executa o lote de jobs padrão"
	@echo "  make test           - Compila e executa todas as suítes de teste"
	@echo "  make test_ula       - Executa testes unitários da ULA"
	@echo "  make test_registers - Executa testes dos Registradores"
	@echo "  make test_control_unit - Executa testes da Unidade de Controle refatorada"
	@echo "  make test_cpu       - Executa teste de integração da CPU"
	@echo "  make test_memoria   - Executa testes unitários de Memória"
	@echo "  make test_cpu_memoria - Executa testes CPU + Memória"
	@echo "  make test_core      - Executa testes do Core (Integrante A)"
	@echo "  make test_context   - Executa testes de Contexto e Preempção (Integrante A)"
	@echo "  make test_regressao - Executa teste de Regressão do Baseline (Integrante A)"
	@echo "  make test_scheduler - Executa testes do Escalonador (Integrante C)"
	@echo "  make test_mmu       - Executa testes da MMU e memória paginada (Integrante B)"
	@echo "  make test_replacement - Executa testes das políticas FIFO/LRU (Integrante B)"
	@echo "  make generate_workloads - Gera os tres conjuntos determinísticos de jobs"
	@echo "  make experiments  - Executa E1-E5 e gera CSV e figuras"
	@echo "  make plots        - Gera figuras PDF e PNG a partir de results.csv"
	@echo "  make clean          - Remove os binários e diretório de build"
	@echo "  make help           - Exibe esta mensagem de ajuda"
