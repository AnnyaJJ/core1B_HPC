# Notes

## Notes part 1

Line numbers refer to `part1.c` (OpenMP version) compared with `serial.c`.

- `part1.c 21-21`. Motivation: in `dxdt`, the variables `up, down, left, right, _u, _v, lapu, lapv` are declared outside the loop and are shared by default; without `private(...)` the threads would overwrite each other and mix values from different cells (race condition). Impact: `#pragma omp parallel for private(...)` splits the rows `i` among threads, each with its own copy of these variables; the result is correct, and this is the loop with the most computation, so it is where most of the speedup comes from.
- `part1.c 33-33`. Motivation: `int idx = i * N + j;` is declared inside the loop, so it is private by scope. Impact: no performance effect; it is redundant with `idx` in the `private(...)` clause on line 21 (the inner declaration shadows it), so it can be removed from the clause or kept for clarity.
- `part1.c 71-71`. Motivation: in `step`, each cell only reads and writes its own entries (`u[idx]`, `v[idx]`, `du[idx]`, `dv[idx]`), with no dependencies between iterations. Impact: `#pragma omp parallel for` parallelizes the update with no race condition risk; since there is little computation per element, the loop is probably limited by memory bandwidth and scales worse than `dxdt`.
- `part1.c 75-75`. Motivation: `idx` is declared and initialized inside the loop so that it is private to each thread, instead of shared as in the serial version. Impact: avoids a race condition on `idx` without needing `private(idx)`.
- `part1.c 90-90`. Motivation: in `norm`, all threads were accumulating into the same variable `nrmx` (race condition). Impact: `reduction(+:nrmx)` gives each thread a private copy and combines them at the end; the result is correct, but the summation order changes, so the norms may differ from the serial output in the last digits (rounding error) and are not bit-for-bit identical.
- `part1.c 93-93`. Motivation: same as in `step`, `idx` is local to the loop so that it is private. Impact: no performance effect; avoids sharing `idx` between threads.

## Notes part 2

Line numbers refer to `part2.c` (MPI version) compared with `serial.c`.

- `part2.c 3-8`. Motivation: the MPI header is needed, and `params.h` defines very short macro names (`M`, `N`, `T`, `m`, `d`, `R`...) that could clash with identifiers inside the MPI/system headers. Impact: `<mpi.h>` and the system headers are included before `params.h`; no runtime effect, it only avoids compilation errors.
- `part2.c 11-21`. Motivation: with distributed memory, each process cannot see the whole grid, so the domain must be split. A 1D decomposition by rows is the simplest because rows are contiguous in memory (row-major) and each rank only has two neighbors. Impact: each rank stores only `rows + 2` rows (its block plus two ghost rows), so memory per process drops as processes are added, and only one row per neighbor has to be communicated per step.
- `part2.c 23-32`. Motivation: in `init_local`, the value of a cell depends on its position in the whole grid (`tanh((i - M / 2) / 16.0)`), and each rank now loops only over its own rows. Impact: the loop runs over local rows `li = 1..rows` and uses the global index `i = start + li - 1` and the global size `MG` in the formula, so the initial state is the same as in the serial code.
- `part2.c 36-45`. Motivation: the stencil in `dxdt_local` needs the row above and below each cell, which belong to a neighbor rank at the block edges. Impact: `exchange_halo` swaps boundary rows with `MPI_Sendrecv` (first row down, last row up) before each time step; `MPI_Sendrecv` avoids deadlock, and `MPI_PROC_NULL` at the first and last rank makes the edges do nothing. It is the only point-to-point communication (2 messages of `N` doubles per neighbor, for `u` and for `v`), and it is the main parallel overhead.
- `part2.c 47-85`. Motivation: `dxdt_local` must give the same result as the serial code. Impact: the loop uses local rows (`li`), but the physical boundary conditions (`i == 0`, `i == MG - 1`) and the stimulus `stim(i, j)` use the global index `i`, and the neighbor rows come from the ghost rows when they belong to another rank. Results are identical to the serial version.
- `part2.c 87-96`. Motivation: in `step_local`, each cell only depends on itself, so no communication is needed. Impact: the loop only runs over the local rows `1..rows`, with no change in the operations.
- `part2.c 99-109`. Motivation: the norm is a sum over the whole grid, but each rank only has part of it. Impact: `norm_local` returns the local partial sum; the global value is built in `main` with a reduction.
- `part2.c 119-123`. Motivation: weak scaling needs the work per process to stay constant, while strong scaling needs the total work to stay constant. Impact: compiling with `-DWEAK_SCALING` makes the global grid `M * size` rows (each rank always owns `M` rows); without it the grid stays `M` rows and is split among the ranks. This also allows checking the MPI code against the serial output (strong scaling, same grid).
- `part2.c 130-133`. Motivation: the number of rows may not be divisible by the number of processes. Impact: block distribution where the first `rem` ranks get one extra row, with `start` as the first global row of each rank; the load is balanced to within one row.
- `part2.c 140-144`. Motivation: each rank only needs its own block. Impact: arrays of `(rows + 2) * N` doubles allocated with `calloc` (so ghost rows start at zero) instead of `M * N` on every process.
- `part2.c 155-156, 184-185`. Motivation: measuring the wall time of the parallel part consistently. Impact: `MPI_Barrier` so all ranks start together, and `MPI_Reduce` with `MPI_MAX` of each rank's time, since the run finishes when the slowest rank finishes; rank 0 prints this wall time of the time loop.
- `part2.c 163-164`. Motivation: `dxdt_local` reads `u` and `v` from neighbor cells, so the ghost rows must be current at every step. Impact: `exchange_halo` is called for `u` and `v` at the start of each time step, before `dxdt_local` (`du` and `dv` need no exchange because they are only read at the same cell).
- `part2.c 172-179`. Motivation: the norms of `u` and `v` are needed on rank 0 only, every `m` steps. Impact: one `MPI_Reduce` with `MPI_SUM` on both partial sums at once (an array of 2 doubles) instead of two separate collectives; only rank 0 stores the result in `stats`. As with `reduction` in OpenMP, the summation order changes, so the last digits may differ from the serial output.
- `part2.c 188-198`. Motivation: all ranks would write the same file at the same time. Impact: only rank 0 writes the output, to `part2.dat` (a different name from `serial.dat`, so the files are not overwritten when comparing).
- `part2.c 23, 47, 87, 99`. Motivation: `params.h` already declares `init`, `dxdt`, `step` and `norm` with the serial signatures, so defining them with extra arguments (`rows`, `start`, `MG`) gave "conflicting types" compilation errors. Impact: the MPI versions are renamed `init_local`, `dxdt_local`, `step_local` and `norm_local` (and their calls on lines 153, 166, 168 and 172); the code logic does not change, and `params.h` stays untouched.

## Diagnosis

| version | threads or processes | time (s) | speedup | efficiency | notes |
|---------|----------------------|----------|---------|------------|-------|
| serial  | 1                    | 1023.585 | 1       | 1          | wall time 17 min 3.585 s, node, flags, commit |
| OpenMP  | 4                    | 630      | 1.62    | 0.41       | strong scaling; job 19696550; `sacct` Elapsed 00:10:30, TotalCPU 41:46.230, COMPLETED; `shared` queue, 1 node, 4 cores; `cc -O2 -fopenmp`; `OMP_NUM_THREADS=4`; commit |
| MPI     | p                    | t_p      | p · t₁ / t_p | t₁ / t_p | weak scaling; node, flags, commit |

How the values are computed:

- Strong scaling (OpenMP, fixed problem size): speedup = t₁ / t_p, efficiency = speedup / p.
- Weak scaling (MPI, problem size grows with p): scaled speedup = p · t₁ / t_p, efficiency = t₁ / t_p.
- t₁ is the serial wall time at the base problem size.
