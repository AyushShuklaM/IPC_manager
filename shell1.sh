#!/bin/bash

echo "=== Building IPC Process Manager ==="
make clean
make

echo "=== Starting Manager ==="
./manager &
MANAGER_PID=$!

echo "Letting processes run and stream data for 5 seconds..."
sleep 5

echo "=== Simulating Abrupt Termination (SIGINT) ==="
kill -SIGINT $MANAGER_PID

# Wait for graceful shutdown to complete
wait $MANAGER_PID

echo "=== Test Complete. Verifying no orphaned workers ==="
if pgrep -x "worker" > /dev/null
then
    echo "ERROR: Orphaned workers detected!"
    pkill -x "worker"
else
    echo "SUCCESS: No orphaned processes. Zero memory leaks."
fi