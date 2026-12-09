// System headers first: params.h defines short macro names (M, N, T, m, d, R...)
// that could clash with identifiers inside the MPI/system headers.
#include <math.h>   // needed for tanh, used in init function
#include <mpi.h>    // MPI
#include <stdio.h>  // needed for printing
#include <stdlib.h> // needed for malloc and free

#include "params.h" // model & simulation parameters

/* ---------------------------------------------------------------------------
 * Parallelization strategy: 1D domain decomposition by rows.
 *
 * - The global grid has MG rows and N columns. Each rank owns `rows`
 *   consecutive global rows, starting at global row `start`.
 * - Each local array has rows + 2 rows: row 0 and row rows+1 are "ghost" rows
 *   (halo) that hold a copy of the neighbor's boundary row. Local row li
 *   (1..rows) corresponds to global row i = start + li - 1.
 * - Strong scaling (default): MG = M, the rows are split among the ranks.
 *   Weak scaling (compile with -DWEAK_SCALING): MG = M * nprocs, so every rank
 *   always owns M rows, and the total work grows with the number of processes.
 * ------------------------------------------------------------------------- */

void init_local(double *u, double *v, int rows, int start, int MG) {
  for (int li = 1; li <= rows; li++) {
    int i = start + li - 1; // global row index (the model depends on it)
    for (int j = 0; j < N; j++) {
      int idx = li * N + j;
      u[idx] = ulo + (uhi - ulo) * 0.5 * (1.0 + tanh((i - MG / 2) / 16.0));
      v[idx] = vlo + (vhi - vlo) * 0.5 * (1.0 + tanh((j - N / 2) / 16.0));
    }
  }
}

// Fill the two ghost rows of x with the boundary rows of the neighbor ranks.
// Rows are contiguous in memory (row-major), so no derived datatype is needed.
void exchange_halo(double *x, int rows, int rank, int size) {
  int below = (rank > 0) ? rank - 1 : MPI_PROC_NULL;        // owns lower i
  int above = (rank < size - 1) ? rank + 1 : MPI_PROC_NULL; // owns higher i
  // send my first real row down, receive my upper ghost row from above
  MPI_Sendrecv(&x[1 * N], N, MPI_DOUBLE, below, 0, &x[(rows + 1) * N], N,
               MPI_DOUBLE, above, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
  // send my last real row up, receive my lower ghost row from below
  MPI_Sendrecv(&x[rows * N], N, MPI_DOUBLE, above, 1, &x[0], N, MPI_DOUBLE,
               below, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}

void dxdt_local(double *du, double *dv, const double *u, const double *v, int rows,
          int start, int MG) {
  double lapu, lapv, _u, _v;
  int up, down, left, right, idx;
  for (int li = 1; li <= rows; li++) {
    int i = start + li - 1; // global row index
    for (int j = 0; j < N; j++) {
      idx = li * N + j;
      // Physical boundary is decided with the GLOBAL index i; the neighbor
      // row comes from the ghost rows when it belongs to another rank.
      if (i == 0) {
        down = idx;
      } else {
        down = (li - 1) * N + j;
      }
      if (i == MG - 1) {
        up = idx;
      } else {
        up = (li + 1) * N + j;
      }
      if (j == 0) {
        left = idx;
      } else {
        left = idx - 1;
      }
      if (j == N - 1) {
        right = idx;
      } else {
        right = idx + 1;
      }
      _u = u[idx];
      _v = v[idx];
      lapu = u[up] + u[down] + u[left] + u[right] + -4.0 * _u;
      lapv = v[up] + v[down] + v[left] + v[right] + -4.0 * _v;
      du[idx] = DD * lapu + f(_u, _v) + R * stim(i, j); // stim uses global i
      dv[idx] = d * DD * lapv + g(_u, _v);
    }
  }
}

void step_local(const double *du, const double *dv, double *u, double *v, int rows) {
  int idx;
  for (int li = 1; li <= rows; li++) {
    for (int j = 0; j < N; j++) {
      idx = li * N + j;
      u[idx] += dt * du[idx];
      v[idx] += dt * dv[idx];
    }
  }
}

// Partial (local) sum; the global norm is obtained with MPI_Reduce in main.
double norm_local(const double *x, int rows) {
  double nrmx = 0.0;
  int idx;
  for (int li = 1; li <= rows; li++) {
    for (int j = 0; j < N; j++) {
      idx = li * N + j;
      nrmx += (dx * dx) * x[idx] * x[idx];
    }
  }
  return nrmx;
}

int main(int argc, char **argv) {

  MPI_Init(&argc, &argv);
  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // Global number of rows
#ifdef WEAK_SCALING
  int MG = M * size; // weak scaling: M rows per process
#else
  int MG = M; // strong scaling: fixed global size
#endif
  if (MG < size) {
    if (rank == 0)
      fprintf(stderr, "Error: more processes (%d) than rows (%d)\n", size, MG);
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  // Block distribution of the rows (the first `rem` ranks get one extra row)
  int base = MG / size, rem = MG % size;
  int rows = base + (rank < rem ? 1 : 0);
  int start = rank * base + (rank < rem ? rank : rem);

  double t = 0.0;
  int writeInd = 0;
  double stats[T / m][3];

  // Each rank allocates only its block plus 2 ghost rows
  size_t local_size = (size_t)(rows + 2) * N;
  double *u = (double *)calloc(local_size, sizeof(double));
  double *v = (double *)calloc(local_size, sizeof(double));
  double *du = (double *)calloc(local_size, sizeof(double));
  double *dv = (double *)calloc(local_size, sizeof(double));

  // Check for allocation success
  if (!u || !v || !du || !dv) {
    fprintf(stderr, "Error: Failed to allocate memory (rank %d)\n", rank);
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  // initialize the state
  init_local(u, v, rows, start, MG);

  MPI_Barrier(MPI_COMM_WORLD); // all ranks start the clock together
  double t_begin = MPI_Wtime();

  // time-loop
  for (int k = 0; k < T; k++) {
    // track the time
    t = dt * k;
    // update the ghost rows of u and v with the neighbors' data
    exchange_halo(u, rows, rank, size);
    exchange_halo(v, rows, rank, size);
    // evaluate the PDE
    dxdt_local(du, dv, u, v, rows, start, MG);
    // update the state variables u,v
    step_local(du, dv, u, v, rows);
    if (k % m == 0) {
      writeInd = k / m;
      // local partial sums, then one reduction for both norms
      double local[2] = {norm_local(u, rows), norm_local(v, rows)};
      double global[2];
      MPI_Reduce(local, global, 2, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
      if (rank == 0) {
        stats[writeInd][0] = t;
        stats[writeInd][1] = global[0];
        stats[writeInd][2] = global[1];
      }
    }
  }

  // wall time of the time loop = time of the slowest rank
  double wall_local = MPI_Wtime() - t_begin, wall;
  MPI_Reduce(&wall_local, &wall, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

  // only rank 0 writes the output
  if (rank == 0) {
    printf("MPI processes: %d, global grid: %d x %d, wall time: %f s\n", size,
           MG, N, wall);
    FILE *fptr = fopen("part2.dat", "w");
    fprintf(fptr, "#t\t\tnrmus\t\tnrmvs\n");
    for (int k = 0; k < (T / m); k++) {
      fprintf(fptr, "%02.5f\t%02.5f\t%02.5f\n", stats[k][0], stats[k][1],
              stats[k][2]);
    }
    fclose(fptr);
  }

  // Free allocated memory
  free(u);
  free(v);
  free(du);
  free(dv);

  MPI_Finalize();
  return 0;
}
