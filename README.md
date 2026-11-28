# Simulador RISC multicore de 16 bits

Simulador de sistemas operacionais em C++17 com CPU RISC, memória lógica isolada por processo, escalonamento FCFS/SJN/Round Robin/Prioridade, preempção, custo de troca de contexto e execução determinística em múltiplos núcleos.

## Compilar e executar

```sh
make
./simulador
```

Por padrão, o programa carrega `tests/job1_soma.txt`, `tests/job2_vetor.txt` e `tests/job3_loop.txt`. Os relatórios são gravados em `results.csv`, `log/` e `trace.csv`. O CSV recebe uma linha por execução; cada execução ganha seu próprio arquivo de log. O trace padrão é substituído a cada execução.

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
| `--workload NOME` / `--experiment NOME` | Rótulos para organizar os dados |
| `--frames N` | Número de quadros solicitado |
| `--offset-bits N` | Bits de offset, de 1 a 8 |
| `--repl fifo\|lru` | Política de substituição solicitada |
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

O coletor calcula retorno (`término − chegada`), espera (`retorno − CPU`), utilização por núcleo (`ciclos ocupados ÷ duração global`), eficiência por núcleo (`ciclos úteis ÷ (úteis + troca de contexto)`) e throughput (`jobs concluídos ÷ ciclos globais`). O CSV inclui também médias por lote, campos de configuração, baseline singlecore FCFS não preemptivo, speedup e eficiência paralela.

- `results.csv`: uma linha consolidada por execução; o baseline é calculado novamente com os mesmos jobs.
- `log/run-*.log`: configuração e métricas detalhadas por núcleo e processo, um arquivo por execução.
- `log/traces/`: traces individuais das execuções do runner de experimentos.
- `trace.csv`: trace da execução mais recente do runner; em uso manual, trace da execução atual.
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

O script executa E1 (singlecore/multicore), E2 (políticas e modos), E3 (quantum), E4 (quadros e FIFO/LRU) e E5 (escalabilidade) como uma única bateria. Antes de gerar workloads ou abrir arquivos de saída, verifica se `simulador --capabilities` confirma o backend paginado. Enquanto a MMU, os quadros físicos e as políticas de substituição de B não estiverem integrados, a bateria inteira é cancelada sem criar resultados parciais.

Os parâmetros `--frames`, `--offset-bits` e `--repl` já são aceitos e registrados para integração com o backend de memória; no estado atual, o simulador ainda usa uma memória lógica privada por processo. Consulte `./simulador --capabilities` para verificar as capacidades disponíveis.

## Build e limpeza

```sh
make test       # Suítes existentes
make plots      # Refaz as figuras a partir de results.csv
make clean      # Remove binários e saídas geradas
```

`make test` executa a suíte existente do projeto. O alvo `make clean` também remove `results.csv`, `trace.csv`, `log/` e `figs/`.
