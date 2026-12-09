help:
	@echo "Complete your assignment, including files:"
	@echo "	 part1.c, and"
	@echo "	 part2.c, and"
	@echo "	 Makefile, and"
	@echo "	 notes.txt"
	@echo "in this directory and zip it into a file <studentID>.zip where <studentID> is your student ID (e.g. abcd12)."
	@echo ""
	@echo "Be sure to double-check your submission is complete before submitting it."

%.sbatch: %.c params.h
%.dat: %

serial: serial.c
	@echo "Running serial code:" && sbatch serial.sbatch

part1: part1.c
	@echo "Running part 1 code:" && sbatch part1.sbatch

part2: part2.c
	@echo "Running part 2 code:" && sbatch part2.sbatch

check: part1.dat part2.dat serial.dat
	@echo "Checking part1.dat:" && \
	diff -s part1.dat serial.dat; \
	echo "Checking part2.dat:" && \
	diff -s part2.dat serial.dat

clean_outputs:
	for file in part1 part2; do \
		rm -f $$file.dat; \
	done \

clean_executables:
	for file in part1 part2; do \
		rm -f $$file; \
	done \

clean: clean_outputs clean_executables
	rm -f resit.zip slurm*.out

.PHONY: help
