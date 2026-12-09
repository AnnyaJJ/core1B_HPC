## Notes part 1

Line numbers refer to `part1.c` (OpenMP version) compared with `serial.c`.

- `part1.c 11-11`. Motivation: Parallelization of init void, idx is declared outside the loop, need to make it private to avoid race conditions. Impact: As init it´s only called once in the code there´s really no need to parallelise. but if we are doin it we neeed to be carefull with the shared variables. 

- `part1.c 21-21`. Motivation: in dxdt, the variables up, down, left, right, _u, _v, lapu, lapv, are declared outside the loop meaning they are shared by default; without private, the threads would overwrite each other and mix values from different cells generating a race condition. Impact: #pragma omp parallel for private(...) splits the rows i among threads, each with its own copy of these variables; this is the loop with the most computation, so it is where most of the speedup should come from.

- `part1.c 56-56`. makes idx variable declaration a comment cause it's going to be declared and initilize as provate inside the loop on next step

 `part1.c 60-60`. Motivation: Declares idx inside the loop so that it is private to each thread. Impact: avoids a race condition on idx without needing private(idx)

- `part1.c 70-70`. Motivation: in norm, all threads were accumulating into the same variable nrmx (race condition). Impact: reduction(+:nrmx) gives each thread a private copy and combines them at the end.

- `part1.c 93-93`. Motivation: same as in `step`, `idx` is local to the loop so that it is private. Impact: no performance effect; avoids sharing `idx` between threads.

- `part1.c 100-100`. Motivation: the original had #pragma omp parallel for on the time loop over k. Each time step needs the result of the previous one, so the steps cannot run at the same time; Impact: the pragma was removed so the time loop is sequential and the parallelism stays inside each step

### Running part 1

First run: 4 Threads, code was killed when reaching 15  time marked, could no chechk for speed run and eficiency. 

Second run: 8 Threads. Wall time = 00:13:40 = 820 s
t1 = 1,342.293 (runned serial time)
Speed up = t1/tp = 1.636
Efficiency = Speed up / Procesors = 0.204617835


## Notes part 2

Line numbers refer to `part2.c` (MPI version) compared with `serial.c`.

- `part2.c 7-9` Motivation: the original code gave every process the whole grid, with no domain decomposition, so all processes repeated the same work and nothing was gained. A decomposition needs each function to know how many rows it owns, where they start, and the global size.Impact: three file-level variables (MG, rows, start) carry this information, so the function signatures stay unchanged.




