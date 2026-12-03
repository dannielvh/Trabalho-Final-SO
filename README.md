# Simulador RISC multicore de 16 bits

Simulador de sistemas operacionais em C++17 com CPU RISC, memória virtual paginada (MMU, quadros físicos compartilhados, FIFO/LRU), escalonamento FCFS/SJN/Round Robin/Prioridade, preempção, custo de troca de contexto e execução determinística em múltiplos núcleos.

## Compilar e executar

```sh
make
./simulador
```

Por padrão, o programa carrega `tests/job1_soma.txt`, `tests/job2_vetor.txt` e `tests/job3_loop.txt`. Os relatórios são gravados em `results.csv`, `log/`, `trace.csv` e `output.dat`. O CSV recebe uma linha por execução; cada execução ganha seu próprio arquivo de log. Em execuções manuais, o relatório por job é impresso e acrescentado a `output.dat`.

Exemplo com Round Robin preemptivo e custo de troca:

```sh
./simulador --cores 2 --sched rr --preemptive --quantum 4 --ctx-cost 2 \
  --jobs tests/job1_soma.txt tests/job2_vetor.txt tests/job3_loop.txt \
  --out results.csv
```

Opções disponíveis:

| Opção | Descrição |
| --- | --- |
| `--cores N` | Um a 64 núcleos |
| `--sched fcfs\|sjn\|rr\|priority` | Política de escalonamento |
| `--quantum N` | Quantum positivo em ciclos |
| `--preemptive` / `--nonpreemptive` | Modo de execução |
| `--ctx-cost N` | Ciclos cobrados ao trocar de processo |
| `--jobs ARQUIVOS...` | Jobs que compõem a carga |
| `--out CAMINHO` | CSV consolidado; padrão `results.csv` |
| `--trace CAMINHO` | CSV do trace; padrão `trace.csv` |
| `--workload NOME` / `--experiment NOME` | Rótulos para organizar os dados |
| `--frames N` | Quantidade de quadros físicos; sem o valor, usa uma página por processo |
| `--offset-bits N` | Bits de offset (tamanho da página = 2^N palavras), de 1 a 8 |
| `--repl fifo\|lru` | Política de substituição de quadros |
| `--help` | Lista as opções |

Prioridade numérica maior é escalonada primeiro; empates são resolvidos pela chegada. Sem `.burst`, o SJN usa a quantidade estática de instruções como estimativa. Todos os jobs do lote chegam no ciclo zero.

## Formato dos jobs

Cada instrução é uma palavra hexadecimal de 16 bits. A seção `.data` contém pares `endereço valor`; comentários podem começar com `//` ou `#`. Os metadados opcionais `.priority N` e `.burst N` podem aparecer antes do código ou da seção de dados. `.burst` é uma estimativa em ciclos usada pelo SJN; nos arquivos gerados, o valor é definido explicitamente.

```text
.priority 5
.burst 8
100A
110B
2201
320C
F000
.data
0A 0005
0B 0007
0C 0000
```

O programa e os endereços de dados devem caber no espaço lógico de 256 palavras.

## Métricas e arquivos de saída

O coletor calcula retorno (`término − chegada`), espera (`retorno − CPU`), utilização por núcleo (`ciclos ocupados ÷ duração global`), eficiência por núcleo (`ciclos úteis ÷ (úteis + troca de contexto)`) e throughput (`jobs concluídos ÷ ciclos globais`). A MMU registra faltas de página, acertos, substituições e taxa de faltas, por processo e de forma agregada; cada falta custa 50 ciclos. O CSV inclui também médias por lote, campos de configuração, baseline singlecore FCFS não preemptivo, speedup e eficiência paralela.

- `results.csv`: uma linha consolidada por execução; o baseline é calculado novamente com os mesmos jobs.
- `log/run-*.log`: configuração e métricas detalhadas por núcleo e processo, um arquivo por execução.
- `log/traces/`: traces individuais das execuções do runner de experimentos.
- `trace.csv`: trace da execução mais recente do runner; em uso manual, trace da execução atual.
- `output.dat`: relatório por job (CPU, registradores, instruções, RAM, disco e clock) em modo append nas execuções manuais.
- `figs/`: figuras em PNG e PDF geradas do CSV.

## Workloads e experimentos

Gere os três conjuntos determinísticos de 20 jobs cada (CPU-bound, memory-bound e mistos):

```sh
make generate_workloads
```

A semente padrão é `20261125`; é possível alterá-la com `python3 workloads/generate_workloads.py --seed N`. Para executar E1–E5 e gerar as figuras:

```sh
sh run_experiments.sh
```

O gerador usa apenas a biblioteca padrão do Python. Para produzir as figuras, instale o Matplotlib com `python3 -m pip install -r requirements.txt`.

O script executa E1 (singlecore/multicore), E2 (políticas e modos), E3 (quantum), E4 (quadros e FIFO/LRU, com páginas de 8 palavras via `--offset-bits 3`) e E5 (escalabilidade) como uma única bateria. Antes de gerar workloads ou abrir arquivos de saída, verifica se `simulador --capabilities` confirma o backend paginado (`paging=1`, `replacement=1`); sem essa capacidade, a bateria é cancelada para não gerar resultados parciais.

Os parâmetros `--frames`, `--offset-bits` e `--repl` controlam de fato a memória paginada. Sem `--frames`, o número de quadros é igual ao total de páginas dos processos e não há substituições. Consulte `./simulador --capabilities` para verificar as capacidades disponíveis.

## Documentação e auditoria

A pasta `docs/` reúne o enunciado da Fase 1, a documentação e o manual da Fase 1, o artigo consolidado da fase multicore e o planejamento de tarefas.

| Caminho | Conteúdo |
| --- | --- |
| `docs/enunciado/Pratica0.pdf` | Especificação da Fase 1 (processamento em lote e arquitetura RISC de 16 bits). |
| `docs/fase1/SO_Documentação.pdf` | Documentação final da Fase 1 (CPU, memória, loader, clock, resultados). |
| `docs/fase1/SO_ManualAssembly.pdf` | Manual da ISA: registradores, formatos de instrução, opcodes, formato de job e mapa de memória. |
| `docs/artigo/artigo.tex` | Artigo consolidado da fase multicore/SO, com preâmbulo LaTeX, arquitetura, metodologia, resultados e conclusão. |
| `docs/planejamento/divisao.pdf` | Divisão de tarefas e distribuição das seções do artigo. |

### Conformidade com a Prática 0 (Fase 1)

| Entregável exigido | Situação | Evidência |
| --- | --- | --- |
| Código-fonte em C/C++, comentado e modular | Atendido | `src/`, `loader/`, `main.cpp`; módulos de CPU, ULA, UC, registradores, memória, loader e relatórios. |
| Manual do Assembly (formatos, registradores e opcodes) | Atendido | `docs/fase1/SO_ManualAssembly.pdf` descreve 8 registradores, formatos R/I/J, tabela de opcodes e formato dos jobs. |
| Pelo menos 2 cargas de teste funcionais | Atendido | `tests/job1_soma.txt`, `tests/job2_vetor.txt`, `tests/job3_loop.txt` e os conjuntos em `workloads/`. |
| Leitura de lote de arquivos `.txt` | Atendido | `loader/parser.cpp` e `--jobs` no `main.cpp`. |
| Relatório de execução por job no terminal | Atendido | `src/output_report.cpp` imprime o relatório por job em execuções manuais, além do resumo consolidado. |
| Arquivo `output.dat` com o relatório por job | Atendido | `src/output_report.cpp` acrescenta ao `output.dat` o estado da CPU, registradores, instruções, RAM, disco e clock de cada job. |
| Validação dos ciclos de referência | Atendido | `make test` reproduz 58, 59 e 73 ciclos para os três jobs. |

### Divergências entre a documentação da Fase 1 e o código atual

A documentação em `docs/fase1/` descreve a implementação legada da Fase 1. O código atual já foi refatorado para a fase multicore/SO, o que gera as diferenças abaixo.

| Tema | Documentação da Fase 1 | Código atual |
| --- | --- | --- |
| Endereçamento | Base física 512 (`OS_RESERVED_MEM`), com soma de 512 em `LOAD`/`STORE`/`BEQ`/`JUMP`. | `ProcessMemory` lógica por processo, com 256 palavras úteis e `PC` iniciando em `0x0000`; o `+512` foi removido da UC. |
| Memória | RAM global de 65.536 palavras com 512 reservadas ao SO. | Memória lógica privada por processo com tabela de páginas, MMU e quadros físicos compartilhados; `--capabilities` retorna `paging=1` e `replacement=1`. |
| Relatório | `output.dat` em modo append e relatório por job no terminal. | Relatório por job em `output.dat` e no terminal em execuções manuais; `results.csv`, `log/run-*.log`, `log/traces/` e `trace.csv` para as baterias. |
| Execução | `BatchManager` sequencial (um job por vez). | `Simulator` multicore dirigido a eventos, com FCFS/SJN/RR/Prioridade, preempção e custo de troca de contexto. |
| Metadados de job | Apenas instruções e `.data`. | O parser também aceita `.priority N` e `.burst N`. |
| Penalidade de disco | 50 ciclos por acesso/carga. | A MMU cobra 50 ciclos por falta de página nas baterias; o teste de regressão soma 50 ciclos manualmente porque exercita `ProcessMemory` diretamente. |

### Correções aplicadas

- Estrutura de `docs/` separada por finalidade: enunciado, documentação da Fase 1, artigo e planejamento.
- Artigo consolidado em um único arquivo LaTeX (`docs/artigo/artigo.tex`), reunindo arquitetura, metodologia, reprodutibilidade, resultados e conclusão; os arquivos de seção e o rascunho em Markdown foram removidos.
- Integração da memória paginada ao fluxo principal: MMU, tabelas de páginas por processo, quadros físicos compartilhados e políticas FIFO/LRU, com métricas no CSV, no log e no relatório por job.
- Atualização da tabela de escalabilidade do artigo com os três jobs de referência e paginação ativa: **190 / 131 / 73 ciclos** para 1, 2 e 4 núcleos (speedup **1,00× / 1,45× / 2,60×**).
- Inclusão no artigo dos resultados E2 (políticas e modos), E3 (quantum), E4 (quadros, FIFO/LRU) e E5 (até 8 núcleos), com as figuras geradas em `figs/`.

### Pendências recomendadas

1. **Atualizar a documentação da Fase 1:** incluir errata sobre o endereçamento lógico e a memória paginada, ou manter `docs/fase1/` explicitamente como registro histórico.
2. **Atualizar o manual do Assembly:** documentar `.priority`/`.burst` e o endereçamento lógico do simulador atual, caso o manual deva descrever a versão vigente.
3. **Cargas multipágina (atendido no E4):** a bateria E4 usa `--offset-bits 3` (páginas de 8 palavras), tornando os processos multipágina; com 2 quadros o LRU reduz as faltas médias de 267,3 para 202,3. Resta ampliar os workloads com acessos não sequenciais para explorar *thrashing*.
4. **Bloqueio por E/S e envelhecimento:** modelar espera por disco e políticas de prioridade com envelhecimento (*aging*).

## Verificação rápida

```sh
make
make test

# Regressão do baseline (58 / 59 / 73 ciclos, com a penalidade de 50 ciclos por job)
make test_regressao

# Execução singlecore dos três jobs no fluxo multicore (190 ciclos, com 3 faltas de página)
./simulador --cores 1 --sched fcfs --nonpreemptive --ctx-cost 0 \
  --jobs tests/job1_soma.txt tests/job2_vetor.txt tests/job3_loop.txt

# Escalabilidade: 1, 2 e 4 núcleos (190 / 131 / 73 ciclos)
for c in 1 2 4; do
  ./simulador --cores "$c" --sched fcfs --nonpreemptive --ctx-cost 0 \
    --jobs tests/job1_soma.txt tests/job2_vetor.txt tests/job3_loop.txt
done

# Estado do backend de memória
./simulador --capabilities
```

## Build e limpeza

```sh
make test       # Suítes existentes
make plots      # Refaz as figuras a partir de results.csv
make clean      # Remove binários e saídas geradas
```

`make test` executa a suíte existente do projeto. O alvo `make clean` também remove `results.csv`, `trace.csv`, `log/` e `figs/`.
