CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
LDFLAGS = -lrt

all: manager worker

manager: manager.c
	$(CC) $(CFLAGS) -o manager manager.c $(LDFLAGS)

worker: worker.c
	$(CC) $(CFLAGS) -o worker worker.c $(LDFLAGS)

clean:
	rm -f manager worker /tmp/ipc_fifo
	rm -dev/shm/ipc_shm 2>/dev/null || true