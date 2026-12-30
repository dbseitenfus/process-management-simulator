#ifndef DEVICE_H
#define DEVICE_H

#include "fila.h"
#include "pcb.h"

/* Dispositivo de E/S: atende um processo por vez, em ordem de chegada. */
typedef struct Device {
    int attendanceTime;  /* ciclos necessários para atender um processo */
    Fila *queue;         /* processos aguardando atendimento */
    PCB *process;        /* processo em atendimento, ou NULL se ocioso */
} Device;

/* Cria um dispositivo ocioso, com a fila vazia. */
Device createDevice(int attendanceTime);

#endif
