#ifndef PCB_H
#define PCB_H

/*
 * Estados de um processo.
 * Antes de chegar ao sistema (tCPU < tInicio) o processo tem o valor -1,
 * impresso como "--" na saída.
 */
typedef enum State {
    NEW_READY,   /* chegou neste ciclo; entra na fila de prontos no próximo */
    READY,       /* na fila de prontos, aguardando a CPU */
    RUNNING,     /* em execução na CPU */
    BLOCKED,     /* na fila de um dispositivo ou em atendimento */
    TERMINATED   /* finalizado */
} State;

/* Bloco de controle de processo (Process Control Block). */
typedef struct PCB {
    int pid;           /* identificador, a partir de 1 */
    int tInicio;       /* ciclo de chegada ao sistema */
    int pc;            /* posição atual no vetor cycles */
    int cyclesLength;  /* quantidade de elementos de cycles */
    int *cycles;       /* índices pares: ciclos de CPU restantes no surto;
                          índices ímpares: número do dispositivo (a partir de 1) */
    State state;       /* estado atual */
    int tDevice;       /* ciclos restantes no atendimento do dispositivo */
    int *deviceTime;   /* ciclos em BLOCKED por dispositivo (fila + atendimento) */
    int waitingTime;   /* ciclos no estado READY */
    int tEnd;          /* ciclo em que o processo terminou */
} PCB;

/* Cria um PCB zerado, ainda fora do sistema. O vetor cycles é preenchido por quem chama. */
PCB createProcess(int pid, int tInicio, int cyclesLength, int nDisp);

/* Imprime o nome do estado na saída padrão. */
void printState(State state);

#endif
