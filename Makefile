# Makefile for Hospital Patient Triage & Bed Allocator Project
# Members: Ali Shahbaz(24F-6061) & Moeen(24F-0757)

# Configuration
CC = gcc
# CFLAGS: Giving flags to compiler
CFLAGS = -Wall -pthread -std=c11

# Source Files
ADMISSIONS_SRC = src/admissions.c
PATIENT_SIM_SRC = src/patient_simulator.c

# Executables
ADMISSIONS_BIN = admissions
PATIENT_SIM_BIN = patient_simulator

#---Targets---
#1. all(build everything important)

all: $(ADMISSIONS_BIN) $(PATIENT_SIM_BIN)

# rule to compile admissions.c into admissions executable
$(ADMISSIONS_BIN): $(ADMISSIONS_SRC)
	$(CC) $(CFLAGS) $< -o $@

# rule to  compile patient_simulator.c into patient_simulator- executable
$(PATIENT_SIM_BIN): $(PATIENT_SIM_SRC)
	$(CC) $(CFLAGS) $< -o $@

#2. run(target to start simulation)
run: all
	./scripts/start_hospital.sh
# run depends on "all" to ensure everything is compiled

#3. clean( clean up compiled files and IPC resources)
clean:
	# attempt to stop the hospital gracefully (if it's running) 
	# taking or with true to ensure if stop fails clean should proceed
	./scripts/stop_hospital.sh || true
	# remove compiled files,temp files, named pipe 
	rm -f $(ADMISSIONS_BIN) $(PATIENT_SIM_BIN)
	rm -f admissions_pid.txt schedule_log.txt memory_log.txt patient_log.txt
	rm -f /tmp/discharge_fifo
	# -f stands for forcefully
	echo "Cleaned up project files and temporary IPC resources."

#4. test
test: all
	./scripts/stress_test.sh




