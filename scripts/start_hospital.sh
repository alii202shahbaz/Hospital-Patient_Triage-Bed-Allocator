#!/bin/bash
# Purpose : Initialize IPC resources and launch the admissions
#           manager process in the background.
# Usage : ./scripts/start_hospital.sh

# Define IPC resource identifiers (must be consistent with stop_hospital.sh and C code)
# These are placeholders for actual keys/names used in later phases.
SHM_KEY=12345                 
# key for system shared memory resources
FIFO_PATH="/tmp/discharge_fifo"
mkfifo /tmp/arrival_fifo
 # Path for a Named Pipe (FIFO)
SEMAPHORE_NAME_BEDS="/hospital_beds_sem"
 # Name for a POSIX Named Semaphore
PID_FILE="admissions_pid.txt"
 # File to store the PID of the admissions process

# --- Startup Banner ---
echo "===================================================="
echo "    HOSPITAL PATIENT TRIAGE & BED ALLOCATOR"
echo "                SYSTEM STARTUP"
echo "===================================================="
echo "[INFO] Initializing system (Phase 1)..."

# 1. Initialize shared memory segment and semaphores (as placeholders).
echo "[IPC] Attempting to clean up any previous IPC resources to ensure a clean start..."
# 'ipcs -m' lists System V shared memory segments.
# 'grep "$SHM_KEY"' filters for lines containing our key.
# 'awk '{print $2}' extracts the 2nd column (the SHM ID).
# 'xargs -r ipcrm -m' takes these IDs and removes the segments. '2>/dev/null' suppresses errors.
ipcs -m | grep "$SHM_KEY" | awk '{print $2}' | xargs -r ipcrm -m 2>/dev/null
echo "[IPC] Shared memory with key $SHM_KEY cleaned up (if it existed)."

# 'sem_unlink' removes a POSIX named semaphore.
sem_unlink "$SEMAPHORE_NAME_BEDS" 2>/dev/null
echo "[IPC] Named semaphore '$SEMAPHORE_NAME_BEDS' unlinked (if it existed)."

# Named Pipe (FIFO) creation:
if [ -p "$FIFO_PATH" ]; then # Check if FIFO already exists (-p tests for named pipe file type)
    echo "[FIFO] Removing existing named pipe: $FIFO_PATH."
    rm "$FIFO_PATH"
fi
mkfifo "$FIFO_PATH" # Create the named pipe
echo "[FIFO] Created named pipe: $FIFO_PATH."
echo "[INFO] IPC resource placeholders prepared for a fresh start."

# 2. Print a startup banner showing ward capacity.
# Values from Section 3.2, Table 3 of the manual.
echo "[WARD] Ward Configuration:"
echo "         ICU: 4 beds (3 care units each)"
echo "         Isolation: 4 beds (2 care units each)"
echo "         General Ward: 12 beds (1 care unit each)"
echo "       Total Simulated Care Units: $(( (4*3) + (4*2) + (12*1) ))"

# 3. Launch the admissions manager process in the background.
echo "[ACTION] Launching Admissions Manager process..."
# './admissions &' runs our compiled C program in the background.
# The '&' is crucial; it allows the script to continue running after starting 'admissions'.
./admissions 
ADMISSIONS_PID=$! # '$!' stores the Process ID (PID) of the last background command.
echo "[INFO] Admissions Manager started with PID: $ADMISSIONS_PID"

# Save the PID to a file so stop_hospital.sh can find and terminate it later.
echo "$ADMISSIONS_PID" > "$PID_FILE"
echo "[INFO] Admissions Manager PID saved to $PID_FILE."

# --- Final Instructions ---
echo "----------------------------------------------------"
echo "Hospital system is now running."
echo "To admit patients:      ./scripts/triage.sh <name> <age> <severity 1-10>"
echo "To shut down system:    ./scripts/stop_hospital.sh"
echo "----------------------------------------------------"

exit 0 # Exit successfully
