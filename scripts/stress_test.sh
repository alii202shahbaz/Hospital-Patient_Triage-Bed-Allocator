#!/bin/bash
# Purpose: Automated stress test (bonus task)
# usage: ./scripts/stress_test.sh

NUM_PATIENTS=20

echo "---Starting Automated Stress Test($NUM_PATIENTS Patient Arrivals)---"
echo "PLease ensure the hospital system is running via './scripts/start/start_hospital.sh' first"
echo ""

sleep 2

for i in $(seq 1 $NUM_PATIENTS); do
	NAME="TestPatient_$(printf "%02d" $i)"
	AGE=$(( (RANDOM % 80) + 1 ))
	SEVERITY=$(( (RANDOM % 10) + 1))

	echo "[TEST] Admitting: $NAME (Age: $AGE, Severity: $SEVERITY) via triange.sh..."
	./scripts/triage.sh "$NAME" "$AGE" "$SEVERITY" > /dev/null &
	sleep 0.1
	echo "[TEST] $NAME admitted. Waiting briefly before next patient..."
	echo ""
done

echo ""
echo "--- All $NUM_PATIENTS test patients have been triggered. ---"
echo "In Phase 1, their triage details are printed to stdout."
echo "----------------------------------------------------------------"

exit 0
