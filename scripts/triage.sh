#!/bin/bash

#purpose : compute triage priority and output patient data
#usage: ./scripts/triage.sh<name><age><severity 1-10>

# if no. of arguments<3
if [ "$#" -ne 3 ]; then
	echo "Error: Incorrect number of arguments"
	echo "Usage: ./scripts/triage.sh<name> <age> <severit 1-10>"
	exit 1
fi

PATIENT_NAME="$1"
PATIENT_AGE="$2"
SEVERITY="$3"

#validating all inputs
#checking if name is empty
if [ -z "$PATIENT_NAME" ]; then
	echo"Error: Patient name cannot be empty."
	exit 1
fi

# age should be a positive no.
if ! [[ "$PATIENT_AGE" =~ ^[0-9]+$ ]] || [ "$PATIENT_AGE" -le 0 ]; then
	echo "Error: Age must be a Positive numberic value."
	exit 1
fi

# checking severity range
if ! [[ "$SEVERITY" =~ ^[0-9]+$ ]] || [ "$SEVERITY" -lt 1 ] || [ "$SEVERITY" -gt 10 ]; then
	echo "Error: Severity must be numeric value between 1 and 10."
	exit 1
fi

TRIAGE_PRIORITY=0
if   [ "$SEVERITY" -le 2 ]; then
    TRIAGE_PRIORITY=5
elif [ "$SEVERITY" -le 4 ]; then
    TRIAGE_PRIORITY=4
elif [ "$SEVERITY" -le 6 ]; then
    TRIAGE_PRIORITY=3
elif [ "$SEVERITY" -le 8 ]; then
    TRIAGE_PRIORITY=2
else # Severity 9-10
    TRIAGE_PRIORITY=1
fi
 

FORMATTED_RECORD="NAME:$PATIENT_NAME|AGE:$PATIENT_AGE|SEVERITY:$SEVERITY|PRIORITY:$TRIAGE_PRIORITY"
echo "$FORMATTED_RECORD"

echo "[Triage] Patient: $PATIENT_NAME (Age: $PATIENT_AGE), Severity: $SEVERITY --> Triage Priority: $TRIAGE_PRIORITY"
echo "$FORMATTED_RECORD" > /tmp/arrival_fifo &
# making it non blocking write
exit 0

