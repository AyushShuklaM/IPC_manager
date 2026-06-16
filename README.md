# IPC Process Manager

## Overview
A custom Linux process supervisor engineered in C utilizing system calls to securely spawn, monitor, and terminate concurrent tasks. 

## Features
- **Process Supervision**: Uses `fork()`, `execvp()`, and `waitpid()` for child process management.
- **Bidirectional Data Streaming**: Real-time communication via Named Pipes (FIFOs).
- **Shared Memory Synchronization**: POSIX Shared Memory (`shm_open`, `mmap`) secured by POSIX Semaphores to track active connections and global states safely.
- **Robust State-Management**: Custom signal handling routines (`sigaction`) to intercept `SIGINT`/`SIGTERM`, guaranteeing graceful exits, zero memory leaks, and the prevention of orphaned execution states.

## Build and Run
```bash
make
./manager