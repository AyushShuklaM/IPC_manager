#ifndef COMMON_H
#define COMMON_H

#include <semaphore.h>

#define FIFO_PATH "/tmp/ipc_fifo"
#define SHM_NAME "/ipc_shm"
#define SEM_NAME "/ipc_sem"
#define MAX_WORKERS 2
#define BUFFER_SIZE 256


typedef struct {
    sem_t mutex;            // Semaphore for synchronization
    int active_workers;
    int total_messages;
    int system_state;       // 0 = running, 1 = shutting down
} SharedData;

#endif