# Notes

## Notes part 1

- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`
- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`
- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`

## Notes part 2

- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`
- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`
- `<fichero> <línea inicio>-<línea fin>`. Motivation: `<...>` Impact: `<...>`

## Diagnóstico

| versión | hilos o procesos | tiempo (s) | speedup | eficiencia | notas |
|---------|------------------|------------|---------|------------|-------|
| serial  | 1                | t₁         | 1       | 1          | nodo, flags, commit |
| OpenMP  | p                | t_p        | t₁ / t_p | speedup / p | nodo, flags, commit |
| MPI     | p                | t_p        | t₁ / t_p | speedup / p | nodo, flags, commit |
