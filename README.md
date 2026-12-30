# Simulador de Gerência de Processos

Simulador, em C, do ciclo de vida de processos em um sistema com uma CPU e vários dispositivos de E/S. Trabalho da disciplina de Sistemas Operacionais "A" da UFSM, Profa. Patrícia Pitthan.

**Autor:** Daniel Brenner Seitenfus

A CPU é compartilhada por *Round Robin*, com fatia de tempo de 4 ciclos. Cada dispositivo atende um processo por vez, em ordem de chegada (FIFO). O projeto está descrito em detalhe no [relatório](Documentação.pdf).

## Compilar e executar

É necessário um compilador C, como o GCC ou o Clang.

```sh
gcc -o main t2-daniel-simulator.c pcb.c fila.c device.c
./main
```

O programa não recebe argumentos: lê `input1.txt` e grava `output1.txt`, ambos no diretório atual. O arquivo de saída é sobrescrito a cada execução.

Para simular outra entrada sem alterar os arquivos do repositório, execute em outro diretório:

```sh
mkdir -p /tmp/simulacao
cp input.txt /tmp/simulacao/input1.txt
SIMULADOR="$PWD/main"
(cd /tmp/simulacao && "$SIMULADOR" && cat output1.txt)
```

## Entrada

```text
3 3 2 5 7
0 5 1 1 3 1
2 2 2 3 3 5 2 4
3 7 2 2
```

A primeira linha traz o número de processos, o número de dispositivos e o tempo de atendimento de cada dispositivo. No exemplo, são 3 processos e 3 dispositivos, que levam 2, 5 e 7 ciclos.

Cada linha seguinte descreve um processo: o instante de chegada e, depois, uma alternância entre surtos de CPU e números de dispositivo, começando e terminando com CPU. A linha `0 5 1 1 3 1` significa:

| Valor | Significado |
|---|---|
| `0` | chega no ciclo 0 |
| `5` | usa a CPU por 5 ciclos |
| `1` | usa o dispositivo 1 |
| `1` | usa a CPU por 1 ciclo |
| `3` | usa o dispositivo 3 |
| `1` | usa a CPU por 1 ciclo e termina |

O leitor de entrada exige que:

- todo valor tenha **um único dígito** (0 a 9);
- os valores sejam separados por exatamente um espaço, sem espaços no fim da linha;
- toda linha, inclusive a última, termine com quebra de linha.

## Saída

Há uma linha por ciclo, com o estado de cada processo:

```text
<18> | P01 state: running | P02 state: blocked d3 | P03 state: blocked d2 |
```

| Estado | Significado |
|---|---|
| `--` | ainda não chegou |
| `new_ready` | chegou neste ciclo |
| `ready` | aguarda a CPU na fila de prontos |
| `running` | em execução |
| `blocked dN` | bloqueado no dispositivo N |
| `blocked queue dN` | bloqueado no dispositivo N, que tem processos na fila |
| `terminated` | finalizado |

No fim vêm as estatísticas:

| Campo | Significado |
|---|---|
| `device time dN` | ciclos bloqueado no dispositivo N, somando fila e atendimento |
| `waiting time` | ciclos na fila de prontos |
| `throughput` | tempo de retorno: ciclo de término menos ciclo de chegada |
| `CPU idle time` | ciclos sem processo na CPU, incluindo o ciclo 0 e o último |

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| `t2-daniel-simulator.c` | leitura da entrada, escalonadores, laço de simulação e saída |
| `pcb.c`, `pcb.h` | bloco de controle de processo e estados |
| `fila.c`, `fila.h` | fila FIFO |
| `device.c`, `device.h` | dispositivo de E/S |
| `input*.txt`, `output*.txt` | entradas de exemplo e suas saídas |
| `Documentação.pdf` | relatório do trabalho |

## Limitações conhecidas

- **Último surto de CPU truncado.** Um processo é finalizado assim que chega ao último surto, então executa no máximo 1 ciclo dele. Se precisar esperar na fila de prontos, aparece como `terminated`, volta a `running` por um ciclo e termina de novo (P03 nos ciclos 26 a 29 de `output1.txt`). Um processo com um único surto termina no ciclo 0 sem executar.
- **Marcação `queue` imprecisa.** A função `possui` retorna verdadeiro para qualquer fila não vazia. Por isso, o processo em atendimento também aparece como `queue` quando há outro esperando.
- **Valores com mais de um dígito são lidos errado.** Isso afeta `input2.txt`: os tempos `8 15 9` são lidos como 8, 1 e -16, e os dispositivos 2 e 3 atendem em 1 ciclo. Logo, `output2.txt` não corresponde aos tempos pretendidos.
- **Sem tratamento de arquivo ausente.** Se `input1.txt` não existir, o programa falha com erro de segmentação.
