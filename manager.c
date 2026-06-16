#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include "common.h"

pid_t worker_pids[MAX_WORKERS];
SharedData *shared_data = NULL;
int fifo_fd = -1;
int shm_fd = -1;

// Forward declarations
void cleanup();
void handle_signal(int sig);

int main() {
    printf("[Manager] Starting IPC Process Manager...\n");

    // 1. Setup Signal Handling
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // 2. Setup Named Pipe (FIFO)
    if (mkfifo(FIFO_PATH, 0666) == -1 && errno != EEXIST) {
        perror("[Manager] mkfifo failed");
        exit(EXIT_FAILURE);
    }

    // 3. Setup Shared Memory
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("[Manager] shm_open failed");
        cleanup();
        exit(EXIT_FAILURE);
    }
    ftruncate(shm_fd, sizeof(SharedData));
    shared_data = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    
    // Initialize Shared Memory & Semaphore
    sem_init(&shared_data->mutex, 1, 1);
    shared_data->active_workers = 0;
    shared_data->total_messages = 0;
    shared_data->system_state = 0;

    // 4. Spawn Workers
    for (int i = 0; i < MAX_WORKERS; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            // Child process
            char id_str[10];
            sprintf(id_str, "%d", i + 1);
            char *args[] = {"./worker", id_str, NULL};
            execvp(args[0], args);
            perror("[Manager] execvp failed");
            exit(EXIT_FAILURE);
        } else if (pid > 0) {
            worker_pids[i] = pid;
            sem_wait(&shared_data->mutex);
            shared_data->active_workers++;
            sem_post(&shared_data->mutex);
        } else {
            perror("[Manager] fork failed");
        }
    }

    // 5. Monitor & Stream Data via FIFO
    printf("[Manager] Opening FIFO for reading...\n");
    fifo_fd = open(FIFO_PATH, O_RDONLY);
    char buffer[BUFFER_SIZE];

    while (shared_data->system_state == 0) {
        ssize_t bytes_read = read(fifo_fd, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            printf("[Manager Stream] %s", buffer);
        } else if (bytes_read == 0) {
            // Pipe closed, wait briefly
            usleep(100000);
        }
    }

    cleanup();
    return 0;
}

void handle_signal(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        printf("\n[Manager] Received termination signal (%d). Initiating graceful shutdown...\n", sig);
        if (shared_data) shared_data->system_state = 1;
        cleanup();
        exit(0);
    }
}

void cleanup() {
    printf("[Manager] Cleaning up resources...\n");

    // Terminate workers securely
    for (int i = 0; i < MAX_WORKERS; i++) {
        if (worker_pids[i] > 0) {
            printf("[Manager] Terminating worker %d\n", worker_pids[i]);
            kill(worker_pids[i], SIGTERM);
            waitpid(worker_pids[i], NULL, 0);
        }
    }

    if (fifo_fd != -1) close(fifo_fd);
    unlink(FIFO_PATH);

    if (shared_data != MAP_FAILED && shared_data != NULL) {
        sem_destroy(&shared_data->mutex);
        munmap(shared_data, sizeof(SharedData));
    }
    if (shm_fd != -1) close(shm_fd);
    shm_unlink(SHM_NAME);

    printf("[Manager] Shutdown complete. Zero orphans, zero leaks.\n");
}