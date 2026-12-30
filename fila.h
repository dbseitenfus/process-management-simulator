#ifndef FILA_H
#define FILA_H

#include "pcb.h"

/*
 * Fila FIFO de processos, implementada como lista simplesmente encadeada.
 * Guarda apenas ponteiros: os PCBs pertencem à tabela de processos.
 */
typedef struct fila Fila;

/* Aloca uma fila vazia. */
Fila* criar (void);

/* Insere o processo no fim da fila. Encerra o programa se faltar memória. */
void insere (Fila* f, PCB *process);

/* Remove e retorna o primeiro processo, ou NULL se a fila estiver vazia. */
PCB* retira (Fila* f);

/* Retorna verdadeiro se a fila não tiver elementos. */
int vazia (Fila* f);

/* Deveria indicar se o processo está na fila. Na implementação atual, retorna
   verdadeiro para qualquer fila não vazia (ver "Limitações conhecidas" no README). */
int possui(Fila *f, PCB *process);

typedef struct no {
    PCB *process;
    struct no* prox;
} No;

typedef struct fila {
    No* inicio;  /* próximo a sair */
    No* fim;     /* último a entrar */
} Fila;

#endif
