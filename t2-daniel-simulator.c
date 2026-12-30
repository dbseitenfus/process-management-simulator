//
//  t2-daniel-simulator.c
//  process-management-simulator
//
//  Created by Daniel Seitenfus on 11/11/24.
//

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "pcb.h"
#include "fila.h"
#include "device.h"

void init(void);
FILE* openFile(const char *filename);
void checkNewProcesses(PCB *processesTable, int tCPU, int nProc, Fila *readyQueue);
bool isSimulationFinished(PCB *processesTable, int nProc);
PCB* scheduleShortTerm(Fila *readyQueue);
bool isProcessEnd(PCB *process);
void endProcess(PCB *process, int tCPU, Fila *terminatedQueue);
void run(PCB *processesTable, int nProc, Device *devicesTable, int nDisp, Fila *readyQueue, Fila *terminatedQueue);
void handleDevices(Device *devicesTable, int nDisp);
void printOutput(FILE *outputFile, int tCPU, PCB *processesTable, Device *devicesTable, int nProc, int nDisp);
void printReport(FILE *outputFile, PCB *processTable, int tCPU, int nProc, int nDisp, int cpuIdleTime);
void printStateToFile(FILE *outputFile, State state);

int main(int argc, const char * argv[]) {
    init();
    return 0;
}

/* Abre o arquivo para leitura; retorna NULL se não conseguir. */
FILE* openFile(const char *filename) {
    FILE *fptr = fopen(filename, "r");
    
    if(fptr == NULL) {
      printf("\nNão foi possível abrir o arquivo.");
        return NULL;
    }

    return fptr;
}

/* A simulação acaba quando todos os processos estão em TERMINATED. */
bool isSimulationFinished(PCB *processesTable, int nProc) {
    for(int i=0; i<nProc; i++) {
        PCB process = processesTable[i];
        if(process.state != TERMINATED) {
            return false;
        }
    }

    return true;
}

/* Marca como NEW_READY os processos cujo tInicio é o ciclo atual. */
void checkNewProcesses(PCB *processesTable, int tCPU, int nProc, Fila *readyQueue) {
    for(int i=0; i<nProc; i++) {
        PCB *process = &processesTable[i];
        if(process->state == -1 && process->tInicio == tCPU) {
            process->state = NEW_READY;
        }
    }
}

/* Escalonador de curto prazo: entrega a CPU ao primeiro da fila de prontos (ou NULL). */
PCB* scheduleShortTerm(Fila *readyQueue) {
    PCB *scheduledProcess = retira(readyQueue);
    if(scheduledProcess != NULL) scheduledProcess->state = RUNNING;
    return scheduledProcess;
}

/* Verdadeiro se o processo está no último elemento de cycles,
   mesmo que ainda restem ciclos de CPU nesse surto. */
bool isProcessEnd(PCB *process) {
    return process->pc >= process->cyclesLength-1;
}

/* Finaliza o processo e registra o ciclo de término. */
void endProcess(PCB *process, int tCPU, Fila *terminatedQueue) {
    process->state = TERMINATED;
    process->tEnd = tCPU;
    insere(terminatedQueue, process);
}

/* Finaliza todo processo que já está no último elemento de cycles. */
void checkProcessEnd(PCB *processTable, int tCPU, int nProc, Fila *terminatedQueue) {
    for(int i=0; i<nProc; i++) {
        PCB *process = &processTable[i];
        if(isProcessEnd(process) && process->state != TERMINATED) { 
            endProcess(process, tCPU, terminatedQueue);
        }
    }
}

void insertProcessInDeviceQueue(PCB *process, Device *device) {
    insere(device->queue, process);
}

/*
 * Escalonador de longo prazo. Em ordem:
 *   1. admite na fila de prontos os processos em NEW_READY;
 *   2. libera os dispositivos que concluíram o atendimento;
 *   3. se o surto de CPU do processo em execução acabou, envia-o ao dispositivo
 *      seguinte ou o finaliza;
 *   4. registra os processos que chegam neste ciclo.
 * Retorna 1 se a CPU foi liberada e 0 caso contrário.
 */
int scheduleLongTerm(PCB *processesTable, PCB *scheduledProcess, Device *devicesTable, int timeSlice, int nProc, int nDisp, int tCPU, Fila *readyQueue, Fila *terminatedQueue){
    int return_type = 0;
    for(int i=0; i<nProc; i++) {
        PCB *process = &processesTable[i];
        if(process->state == NEW_READY) {
            process->state = READY;
            insere(readyQueue, process);
        }
    }

    for(int i=0; i<nDisp; i++) {
        Device *device = &devicesTable[i];
        PCB *process = device->process;
        if(process != NULL) {
            if(process->tDevice <= 0) {
                if(!isProcessEnd(process) && process->state != TERMINATED) { 
                    process->state = READY;
                    device->process->pc++;
                    insere(readyQueue, device->process);
                }
                device->process = NULL;
            }
        }
    }
    if(scheduledProcess != NULL) {
        if(scheduledProcess->cycles[scheduledProcess->pc] == 0) { 
            if(!isProcessEnd(scheduledProcess)) {
                scheduledProcess->pc++;
                int deviceId = scheduledProcess->cycles[scheduledProcess->pc];
                Device *device = &devicesTable[deviceId-1];
                insertProcessInDeviceQueue(scheduledProcess, device);
                scheduledProcess->state = BLOCKED;
            } else {
                endProcess(scheduledProcess, tCPU, terminatedQueue);
            }

            return_type = 1;
        }
    }

    checkNewProcesses(processesTable, tCPU, nProc, readyQueue);

    return return_type;
}


/* Contabiliza o ciclo atual como espera (READY) ou tempo de dispositivo (BLOCKED). */
void calculateStatistics(PCB *processTable, int nProc) {
    for(int i=0; i<nProc; i++) {
        PCB *process = &processTable[i];
        if(process->state == READY) {
            process->waitingTime++;
        }else if(process->state == BLOCKED) {
            process->deviceTime[process->cycles[process->pc]-1]++; 
        }
    }
}

/* Fim da fatia de tempo: devolve o processo ao fim da fila de prontos. */
void preemptProcess(PCB *process, int tCPU, Fila *readyQueue, Fila *terminatedQueue) {
    process->state = READY;
    insere(readyQueue, process);
}

/* Lê os tempos de atendimento da primeira linha. Cada valor deve ter um único dígito. */
void readDevices(Device *devicesTable, int nDisp, char line[100]) {
    int deviceTimeIndex = 4;
    for(int i=0; i<nDisp; i++) {
        int attendanceTime = line[deviceTimeIndex] - '0';
        devicesTable[i] = createDevice(attendanceTime);
        deviceTimeIndex += 2;
    }
}

/* Lê um processo por linha. Cada valor deve ter um único dígito e toda linha,
   inclusive a última, deve terminar com quebra de linha. */
void readProcesses(FILE *file, PCB *processesTable, int nProc, int nDisp) {
    char line[100];
    int pidCounter = 1;
    for(int i=0; i<nProc; i++) {
        fgets(line, sizeof(line), file);
        int tInicio = line[0] - '0';
        int cyclesLength = strlen(line)/2-1;        
        PCB process = createProcess(pidCounter, tInicio, cyclesLength, nDisp);
        process.cycles = (int*) malloc(cyclesLength * sizeof(int));
        int cyclesIndex = 0;
        for(int i=2; i<strlen(line); i+=2) {
            process.cycles[cyclesIndex] =  line[i] - '0';
            cyclesIndex++;
        }
        processesTable[i] = process;
        pidCounter++;
    }
}

/* Lê input1.txt, monta as tabelas e filas e inicia a simulação. */
void init(void) {
    FILE *file = openFile("input1.txt");
    char line[100];
    fgets(line, sizeof(line), file);
    int nProc = line[0] - '0';
    int nDisp = line[2] - '0';

    Device devicesTable[nDisp];
    readDevices(devicesTable, nDisp, line);

    Fila *readyQueue = criar();
    Fila *terminatedQueue = criar();

    PCB processesTable[nProc];
    readProcesses(file, processesTable, nProc, nDisp);

    run(processesTable, nProc, devicesTable, nDisp, readyQueue, terminatedQueue);
}

/* Laço principal: cada iteração é um ciclo de CPU. Grava o resultado em output1.txt. */
void run(PCB *processesTable, int nProc, Device *devicesTable, int nDisp, Fila *readyQueue, Fila *terminatedQueue) {
    FILE *outputFile = fopen("output1.txt", "w");
    int tCPU = 0;
    int timeSlice = 0;
    int cpuIdleTime = 0;
    PCB *scheduledProcess = NULL;

    while(!isSimulationFinished(processesTable, nProc)) {

        checkProcessEnd(processesTable, tCPU, nProc, terminatedQueue);
        int result = scheduleLongTerm(processesTable, scheduledProcess, devicesTable, timeSlice, nProc, nDisp, tCPU, readyQueue, terminatedQueue);
        if(result == 1) {
            scheduledProcess = NULL;
            timeSlice = 0;
        }

        if(scheduledProcess != NULL) {
            if(timeSlice >= 4) { 
                preemptProcess(scheduledProcess, tCPU, readyQueue, terminatedQueue);
                timeSlice = 0;
                scheduledProcess = NULL;
            } 
        }

        if(scheduledProcess == NULL || scheduledProcess->state != RUNNING) { 
            scheduledProcess = scheduleShortTerm(readyQueue); 
            timeSlice = 0;
        }

        if(scheduledProcess != NULL) { 
            scheduledProcess->cycles[scheduledProcess->pc]--;
            timeSlice++;
        } else {
            cpuIdleTime++;
        }

        handleDevices(devicesTable, nDisp);
        
        calculateStatistics(processesTable, nProc);
        printOutput(outputFile, tCPU, processesTable, devicesTable, nProc, nDisp);

        tCPU++;
    }

    printReport(outputFile, processesTable, tCPU, nProc, nDisp, cpuIdleTime);
}

/* Inicia o atendimento nos dispositivos ociosos e avança um ciclo nos ocupados. */
void handleDevices(Device *devicesTable, int nDisp) {
    for(int i=0; i<nDisp; i++) {
        Device *device = &devicesTable[i];
        
        if(device->process == NULL && !vazia(device->queue)) {
            device->process = retira(device->queue);
            device->process->tDevice = device->attendanceTime;
        }
        
        if(device->process != NULL){
            device->process->tDevice--;
        }
    }
}

/* Grava a linha com o estado de todos os processos no ciclo atual. */
void printOutput(FILE *outputFile, int tCPU, PCB *processesTable, Device *devicesTable, int nProc, int nDisp) {
    if(tCPU == 0) {
        fprintf(outputFile, "<%02d> |", tCPU);
    } else {
        fprintf(outputFile, "\n<%02d> |", tCPU);
    }
    
    for(int i=0; i<nProc; i++) {
        PCB *process = &processesTable[i];
        fprintf(outputFile, " P%02d ", process->pid);
        fprintf(outputFile, "state: ");
        printStateToFile(outputFile, process->state);
        if(process->state == BLOCKED) {
            int deviceId = process->cycles[process->pc];
            if(possui(devicesTable[deviceId-1].queue, process)){
                fprintf(outputFile, " queue");
            }
            fprintf(outputFile, " d%d", deviceId);
        }
        fprintf(outputFile, " |");
    }
}

/* Grava as estatísticas finais. "throughput" é o tempo de retorno (tEnd - tInicio). */
void printReport(FILE *outputFile, PCB *processTable, int tCPU, int nProc, int nDisp, int cpuIdleTime) {
    for(int i=0; i<nProc; i++) {
        PCB process = processTable[i];
        fprintf(outputFile, "\n| P%02d ", process.pid);

        for(int j=0; j<nDisp; j++) {
            fprintf(outputFile, " device time d%d: %d,", j+1, process.deviceTime[j]);
        }

        fprintf(outputFile, " waiting time: %d, ", process.waitingTime);
        fprintf(outputFile, "throughput: %d", process.tEnd - process.tInicio);
    }

    fprintf(outputFile, "\nCPU idle time: %d", cpuIdleTime);
}

void printStateToFile(FILE *outputFile, State state) {
    if (state == NEW_READY) {
        fprintf(outputFile, "new_ready");
    } else if (state == READY) {
        fprintf(outputFile, "ready");
    } else if (state == RUNNING) {
        fprintf(outputFile, "running");
    } else if (state == BLOCKED) {
        fprintf(outputFile, "blocked");
    } else if (state == TERMINATED) {
        fprintf(outputFile, "terminated");
    } else {
        fprintf(outputFile, "--");
    }
}
