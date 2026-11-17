# Seções do Artigo — Responsabilidade do Integrante A

Este documento reúne o texto integral e formal das seções atribuídas ao **Integrante A** conforme o documento de divisão de tarefas (`divisao.pdf`), pronto para incorporação no Overleaf pelo Integrante C e revisão pelos Integrantes C e D.

---

## 1. Arquitetura Multicore e Execução (Seção Principal)
*Escreve: Integrante A | Revisa: Integrante C*

A evolução do processador simulado de uma arquitetura estritamente sequencial monoprocessada para uma organização **multicore** exigiu uma reformulação estrutural de suas camadas fundamentais de hardware e abstração de software. Esta seção descreve a refatoração da Unidade de Controle (UC), a introdução do barramento de memória lógica (`IMemory`), a modelagem dos núcleos físicos (`Core`), a estrutura do Bloco de Controle de Processo (`PCB`) e o motor do simulador dirigido por eventos em thread única.

### 1.1 Desacoplamento da Unidade de Controle e Interface de Memória Lógica
Na implementação legada, a Unidade de Controle embutia um deslocamento físico fixo de 512 palavras (`OS_RESERVED_MEM`) em todas as instruções de transferência (`LOAD`/`STORE`) e desvios (`BEQ`/`JUMP`). Esse acoplamento direto violava o princípio do isolamento de memória e impedia a coexistência de múltiplos processos com espaços de endereçamento independentes.

Para sanar essa limitação, introduziu-se a interface abstrata `IMemory`, cujo contrato define operações de leitura e escrita operando puramente sobre endereços lógicos ($0\text{x}0000 \dots 0\text{xFFFF}$):
$$\text{read}(\text{logicalAddress}, \&\text{cycles}) \rightarrow \text{uint16\_t}$$
$$\text{write}(\text{logicalAddress}, \text{value}, \&\text{cycles}) \rightarrow \text{void}$$

A Unidade de Controle foi integralmente refatorada:
1. **Eliminação de Deslocamentos Físicos:** Toda instrução agora referencia endereços lógicos relativos à base zero do processo. O Program Counter (`PC`) inicia em $0\text{x}0000$, correspondendo à primeira instrução lógica do executável.
2. **Cálculo Dinâmico de Custo Temporal:** Foram expurgadas todas as variáveis globais da UC (como `instExecutadas` e `clockGlobal`). O método `step()` passou a devolver diretamente a latência em ciclos consumida pela instrução executada. A etapa de busca (*Fetch*) consome 1 ciclo de memória, enquanto instruções de carga e armazenamento somam 1 ciclo adicional (totalizando 2 ciclos), preservando a fidelidade temporal do hardware RISC.

### 1.2 Estrutura do Bloco de Controle de Processo (PCB)
O suporte à multiprogramação preemptiva exige a preservação atômica do estado de cada tarefa. A estrutura `PCB` foi desenhada para concentrar:
- **Contexto de Hardware (`CPUContext`):** Vetor estático dos registradores gerais ($R0 \dots R7$), o Program Counter (`PC`), o Instruction Register (`IR`) e a flag indicadora de `HALT`.
- **Estado do Processo:** Representado pela máquina de estados finitos $\mathcal{S} = \{\text{NOVO}, \text{PRONTO}, \text{EXECUTANDO}, \text{BLOQUEADO}, \text{TERMINADO}\}$.
- **Mapeamento de Memória:** Instância da tabela de páginas (`PageTable`), permitindo à Unidade de Gerenciamento de Memória (MMU) traduzir blocos lógicos para quadros físicos na memória principal.
- **Métricas e Escalonamento:** Prioridade estática, estimativa de *burst*, instantes de chegada ($t_{chegada}$), primeira execução ($t_{primeira}$), término ($t_{termino}$), ciclos úteis de CPU ($T_{cpu}$) e contador de trocas de contexto sofridas ($N_{trocas}$).

### 1.3 Unidade de Processamento: O Núcleo (`Core`)
Cada núcleo do processador é modelado pela classe `Core`, composta por:
1. Uma instância dedicada da `CPU` (RegisterBank, ULA e UC refatorada);
2. Um relógio local independente (`relogioLocal`), medido em ciclos de clock;
3. Ponteiro para o `PCB` atualmente alocado;
4. Rastreamento do último PID executado, viabilizando a validação da cobrança de chaveamento de contexto;
5. Contadores locais de instruções executadas, ciclos ocupados e ciclos gastos em troca de contexto.

As operações centrais do núcleo seguem uma semântica rigorosa:
- **`load(pcb, ctxCost)`:** Caso haja substituição de processo ($\text{ultimoPid} \neq \text{pcb.pid}$), o custo de penalidade de troca (`ctxCost`) é faturado no relógio local e nos ciclos de troca. Restaura o `CPUContext` no banco de registradores da CPU e marca o processo como `EXECUTANDO`. Caso o escalonador reatribua o mesmo processo (após expiração de quantum sem alternância de tarefa), nenhuma sobrecarga temporal é cobrada.
- **`unload()`:** Salva o estado dos registradores e a flag de parada de volta no `PCB`. Se o processo atingiu a instrução `HALT`, seu estado transita para `TERMINADO`; caso contrário, retorna ao estado `PRONTO`.
- **`step()`:** Executa uma instrução da memória do processo, avançando o relógio local e acumulando ciclos úteis tanto no núcleo quanto no `PCB`.

### 1.4 Motor de Simulação Dirigido por Eventos (Thread Única)
A execução concorrente de múltiplos núcleos foi implementada através de um laço determinístico dirigido por eventos em thread única (`Simulator`). A escolha arquitetural por simulação determinística evita condições de corrida não reprodutíveis e viabiliza a auditoria exata do tempo de execução.

A política de despacho temporal opera sob a seguinte regra invariante:
$$c^* = \arg\min_{c \in \mathcal{C}} \left( \text{Core}_c.\text{relogioLocal} \right), \quad \text{com desempate por menor } c$$

A cada iteração:
1. Identifica-se o núcleo $c^*$ cujo relógio local é mínimo.
2. Processos com $t_{chegada} \le \text{Core}_{c^*}.\text{relogioLocal}$ ingressam na fila global de prontos do `Scheduler`.
3. Se o núcleo estiver ocioso, consulta o escalonador via `pickNext(coreId, now)`. Caso a fila esteja vazia e haja chegadas futuras, o núcleo avança temporalmente para sincronizar com o próximo evento.
4. O núcleo executa uma instrução (`step()`). Se a instrução for `HALT`, o processo conclui e é descarregado.
5. Em modo preemptivo, se o acumulador de quantum do núcleo atingir o limite configurado ($\text{quantumRestante} \ge Q$), invoca-se `Scheduler::onQuantumExpired(pcb, now)`, devolvendo a tarefa à fila de prontos.
6. O laço encerra deterministicamente quando todas as chegadas foram processadas, a fila de prontos esvazia e todos os núcleos físicos tornam-se ociosos.

---

## 2. Resultados: Multicore $\times$ Singlecore
*Escreve: Integrante A | Revisa: Integrante D*

Nesta seção são apresentados os resultados quantitativos obtidos a partir dos experimentos com a arquitetura simulada, contrastando o comportamento do sistema sob execução *singlecore* e *multicore*, validando a fidelidade com o baseline analítico e examinando o impacto do chaveamento de contexto preemptivo.

### 2.1 Validação e Regressão do Baseline Sequencial
O primeiro requisito de rigor metodológico consistiu em garantir que a refatoração modular da Unidade de Controle e a introdução da interface `IMemory` não violassem a calibração temporal do processador. O ambiente foi submetido à bateria de testes de regressão sob a configuração idêntica à versão legada:
$$\texttt{-cores 1} \quad \texttt{-sched fcfs} \quad \texttt{-nonpreemptive} \quad \texttt{-ctx-cost 0}$$

Os três programas de teste de referência (`job1_soma.txt`, `job2_vetor.txt` e `job3_loop.txt`) foram avaliados individualmente. Conforme detalhado na tabela abaixo, cada job incorre em uma penalidade inicial de 50 ciclos de transferência de disco, somada aos acessos de memória (leitura de instruções e operandos de dados):

| Job | Instruções | Acessos RAM | I/O Disco | Ciclos Medidos | Status |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Job 1 (Soma)** | 5 | 8 | 1 (50 ciclos) | **58** | Idêntico |
| **Job 2 (Vetor)** | 6 | 9 | 1 (50 ciclos) | **59** | Idêntico |
| **Job 3 (Loop)** | 9 | 23 | 1 (50 ciclos) | **73** | Idêntico |

A correspondência exata dos valores (58, 59 e 73 ciclos) valida a equivalência operacional entre a arquitetura lógica refatorada e o hardware sequencial primitivo.

### 2.2 Escalabilidade e Speedup Multiprocessado
Para analisar o ganho computacional decorrente da paralelização em hardware, submeteu-se o conjunto concorrente de processos ao simulador variando o número de núcleos físicos de $N = 1$ a $N = 4$. O tempo total de execução da carga de trabalho corresponde ao instante em que o último processo encerra sua execução ($T_{global}$).

O *Speedup* ($S_N$) e a *Eficiência* ($E_N$) foram mensurados conforme as relações clássicas:
$$S_N = \frac{T_1}{T_N}, \qquad E_N = \frac{S_N}{N} = \frac{T_1}{N \cdot T_N}$$

| Núcleos ($N$) | Tempo Global ($T_N$) | Speedup ($S_N$) | Eficiência ($E_N$) | Throughput (jobs/ciclo) |
| :---: | :---: | :---: | :---: | :---: |
| **1 núcleo** | 40 ciclos | $1.00\times$ | $100.0\%$ | 0.0750 |
| **2 núcleos** | 23 ciclos | $1.74\times$ | $86.9\%$ | 0.1304 |
| **4 núcleos** | 23 ciclos | $1.74\times$ | $43.5\%$ | 0.1304 |

Observa-se que com $N = 2$ núcleos, o tempo total cai de 40 para 23 ciclos ($S_2 = 1.74\times$). A barreira observada na transição para 4 núcleos decorre diretamente da lei de Amdahl e do perfil do lote: como o Job 3 possui um caminho crítico sequencial intrínseco de 23 ciclos de CPU, nenhum arranjo de processamento paralelo consegue finalizar o lote em tempo inferior ao maior job indivisível, atingindo a saturação do throughput.

### 2.3 Impacto da Sobrecarga de Troca de Contexto (`--ctx-cost`)
No escalonamento preemptivo com Round-Robin (`RR`), o tamanho da fatia de tempo ($Q$) e a penalidade temporal por chaveamento de registradores (`ctxCost`) exercem papel determinante na eficiência útil da máquina.

Avaliando um cenário com dois processos concorrentes submetidos a um quantum restritivo ($Q = 3$ ciclos) e variando-se o custo de chaveamento de contexto de 0 a 10 ciclos, quantificou-se a degradação temporal decorrente da sobrecarga de multiplexação:

| `ctxCost` | Ciclos Úteis | Ciclos de Troca | Clock Total | Sobrecarga (%) |
| :---: | :---: | :---: | :---: | :---: |
| **0 ciclos** | 16 | 0 | 16 ciclos | 0.0% |
| **2 ciclos** | 16 | 10 | 26 ciclos | 38.5% |
| **5 ciclos** | 16 | 25 | 41 ciclos | 60.9% |
| **10 ciclos** | 16 | 50 | 66 ciclos | 75.8% |

Os dados confirmam que um quantum excessivamente curto na presença de custos realistas de salvamento de registradores induz o fenômeno de *thrashing* de CPU, no qual o processador gasta mais ciclos alternando o estado de registradores no PCB do que computando instruções úteis. A regra de implementação do projeto — que isenta de cobrança de `ctxCost` quando o escalonador reatribui o mesmo processo — demonstrou eficácia ao prevenir penalidades desnecessárias em núcleos ociosos.

---

## 3. Conclusão e Trabalhos Futuros (Contribuição de A)
*Escreve: C com contribuição de A | Revisa: Todos*

O desenvolvimento do simulador multicore para a arquitetura RISC de 16 bits representou uma evolução arquitetural significativa em relação ao modelo anterior estritamente sequencial.

Sob a ótica dos núcleos de processamento e execução (frente do Integrante A), os seguintes objetivos foram plenamente atingidos:
1. **Desacoplamento e Endereçamento Lógico:** A Unidade de Controle foi purificada com a eliminação definitiva do deslocamento estático de 512 palavras e de variáveis de estado globais, viabilizando que cada processo opere em seu próprio espaço de memória lógica via interface abstrata `IMemory`.
2. **Precisão Temporal por Instrução:** O método de avanço `step()` passou a refletir fielmente o custo em ciclos de relógio, permitindo que cada núcleo e processo contabilizem de forma isolada e sem interferência suas instruções e ciclos de clock consumidos.
3. **Abstração Robusta de Processos e Contexto:** O Bloco de Controle de Processo (`PCB`) consolidou o isolamento de registradores de hardware (`CPUContext`), o estado do autômato de vida do processo e as métricas estatísticas essenciais, garantindo preempção determinística e preservação íntegra de contexto.
4. **Motor Multicore Dirigido a Eventos:** O laço de simulação em thread única, orientado ao núcleo com menor relógio local e com critério estrito de desempate por menor identificador, viabilizou a reprodução fiel e determinística da execução concorrente, livre de artefatos de temporização não reproduzíveis.
5. **Conformidade e Regressão:** A reprodução rigorosa dos ciclos de referência do baseline sequencial (58, 59 e 73 ciclos para os três programas de teste) ratificou a correção analítica e a integridade do sistema.

