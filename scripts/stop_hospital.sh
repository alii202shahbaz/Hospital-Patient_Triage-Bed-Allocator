#!/bin/bash
# Purpose : Send SIGTERM to admissions process and clean up shared memory, named semaphores, and named FIFO.
# Usage : ./scripts/stop_hospital.sh


# Define IPC resource identifiers (must be consistent with start_hospital.sh)
SHM_KEY=12345
FIFO_PATH="/tmp/discharge_fifo"
SEMAPHORE_NAME_BEDS="/hospital_beds_sem"
PID_FILE="admissions_pid.txt"

# --- Shutdown Banner ---
echo "===================================================="
echo "    HOSPITAL PATIENT TRIAGE & BED ALLOCATOR"
echo "               SYSTEM SHUTDOWN"
echo "===================================================="

# 1. Send SIGTERM to the admissions process.
#if PID file exists
if [ -f "$PID_FILE" ]; then 
    ADMISSIONS_PID=$(cat "$PID_FILE") #read the file
    # Check if a process with this PID is actually running (ps -p PID > /dev/null checks this quietly)
    if ps -p $ADMISSIONS_PID > /dev/null; then
        echo "[ACTION] Sending SIGTERM to Admissions Manager (PID: $ADMISSIONS_PID)..."
        kill -SIGTERM $ADMISSIONS_PID 
	#send signal and wait
        # '2>/dev/null' suppresses any error if the process already died before 'wait' could catch it.
        wait $ADMISSIONS_PID 2>/dev/null
        echo "[INFO] Admissions Manager (PID: $ADMISSIONS_PID) terminated successfully."
    else
        echo "[WARN] Admissions Manager process (PID: $ADMISSIONS_PID) not found. It might have already stopped or crashed."
    fi
    rm -f "$PID_FILE" # Remove the PID file after use
    echo "[CLEANUP] Removed PID file: $PID_FILE."
else
    echo "[WARN] $PID_FILE not found. Admissions Manager might not have been started or already shut down."
fi

# 2. Clean up shared memory and named semaphores 
echo "[IPC] Cleaning up IPC resources..."
# Shared memory cleanup (same logic as start_hospital.sh cleanup)
ipcs -m | grep "$SHM_KEY" | awk '{print $2}' | xargs -r ipcrm -m 2>/dev/null
echo "[IPC] Shared memory for key $SHM_KEY cleaned up (if it existed)."


sem_unlink "$SEMAPHORE_NAME_BEDS" 2>/dev/null
echo "[IPC] Named semaphore '$SEMAPHORE_NAME_BEDS' unlinked (if it existed)."
rm -f /tmp/arrival_fifo
# Named pipe (FIFO) cleanup
if [ -p "$FIFO_PATH" ]; then # Check if FIFO exists
    rm "$FIFO_PATH"
    echo "[FIFO] Removed named pipe: $FIFO_PATH."
fi

# 3. Print a final ward status summary (Phase 1 placeholder).
echo "----------------------------------------------------"
echo "[REPORT] Final Ward Status Summary (Phase 1 Placeholder):"
echo "         - Beds Freed: N/A (Functionality in later phases)"
echo "         - Total Patients Served: N/A (Functionality in later phases)"
echo "----------------------------------------------------"
echo "Hospital system has been successfully shut down and resources cleaned."

exit 0
