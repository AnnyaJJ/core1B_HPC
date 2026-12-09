*Summative CORE 1B HPC

**Open MP

If we parallelise the for loop in the usual way using OpenMP, we will run into a data race. This arises because
multiple threads are reading from and writing to the variable int sum simultaneously.
..........

Use #pragma omp [...] default(none) with the private(...) and shared(...) clauses to make the data
availability of each variable fully explicit.
.....
sum += x[i]. No tiene que ver con robar trabajo. sum += ... son tres pasos (leer, sumar, escribir) sobre una variable compartida, y dos hilos pueden leer el mismo valor viejo y perder una suma. Soluciones: reduction(+:sum)
.......
dxdt y step no pueden llevar nowait entre ellos, porque step lee du y dv.
......
#pragma omp parallel for hace dos cosas: crea los hilos (abre la región paralela) y reparte el bucle entre ellos.

....
#pragma omp for solo reparte el bucle entre los hilos de una región parallel que ya existe. Por eso va dentro de un #pragma omp parallel { ... }. Sin esa región fuera, se ejecuta con un solo hilo.

Pero dentro de parallel, sí reparte. La ventaja es que abres la región una vez (fuera del bucle k) y haces varios omp for dentro, sin crear hilos 50000 veces.
....
**MPI