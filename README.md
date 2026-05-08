# Hospital-Patient_Triage-Bed-Allocator
A multi-process, multi-threaded C application simulating a 20-bed hospital (4 ICU, 4 isolation, 12 general). Patients arrive via triage.sh, queue in priority order, and are admitted by the Admissions Manager, which forks Patient Simulator processes. Nurse threads monitor beds and handle discharges. 
