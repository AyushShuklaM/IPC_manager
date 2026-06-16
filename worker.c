#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <string.h>
#include "common.h"

int running = 1;

void handle_worker_signal(int sig) {
    if (sig == SIGTERM) {
        running = 0;
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) return EXIT_FAILURE;
    int worker_id = atoi(argv[1]);

    // Setup signal handling
    signal(SIGTERM, handle_worker_signal);

    // Connect to Shared Memory
    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("[Worker] shm_open failed");
        exit(EXIT_FAILURE);
    }
    SharedData *shared_data = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    // Connect to FIFO
    int fifo_fd = open(FIFO_PATH, O_WRONLY);
    if (fifo_fd == -1) {
        perror("[Worker] FIFO open failed");
        exit(EXIT_FAILURE);
    }

    char message[BUFFER_SIZE];
    int local_counter = 0;

    while (running && shared_data->system_state == 0) {
        // Stream data to Manager
        snprintf(message, sizeof(message), "Worker %d heartbeat (Msg %d)\n", worker_id, ++local_counter);
        write(fifo_fd, message, strlen(message));

        // Update global state synchronously
        sem_wait(&shared_data->mutex);
        shared_data->total_messages++;
        sem_post(&shared_data->mutex);

        sleep(1 + (worker_id % 2)); // Stagger output
    }

    // Cleanup on exit
    sem_wait(&shared_data->mutex);
    shared_data->active_workers--;
    sem_post(&shared_data->mutex);

    close(fifo_fd);
    munmap(shared_data, sizeof(SharedData));
    close(shm_fd);

    printf("[Worker %d] Exiting securely.\n", worker_id);
    return 0;
}