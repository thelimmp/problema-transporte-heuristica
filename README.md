# Problema de Transporte — Solver, MODI y Benchmark en C++17

[![CI](https://github.com/thelimmp/problema-transporte-heuristica/actions/workflows/ci.yml/badge.svg)](https://github.com/thelimmp/problema-transporte-heuristica/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![License: MIT](https://img.shields.io/badge/License-MIT-10B981?style=flat-square)

Solver modular, optimizador exacto (**MODI**) y herramienta de benchmark en **C++17** para el **Problema de Transporte** (Investigación de Operaciones). Compara la evolución de una **heurística propia (`v1` → `v2` → `v3`)** frente a los métodos clásicos y el **óptimo global exacto**, con balanceo automático, optimización de caché L1, manejo de degeneración y **49 pruebas unitarias**.

## Evolución de la heurística (`v1` → `v2` → `v3` → `MODI`)

| Método | Penalización / Criterio |
| :--- | :--- |
| **Esquina Noroeste** | Asigna de arriba-izquierda hacia abajo-derecha sin considerar costos. |
| **Costo Mínimo** | Selecciona iterativamente la celda activa de menor costo unitario. |
| **Aproximación de Vogel (VAM)** | Diferencia entre los dos menores costos de cada fila/columna activa. |
| **Heurística Promedio `v1` *(original)*** | $(\min + \max) / 2$ sobre costos activos; desempate por índice. |
| **Heurística Oportunidad `v2`** | $\text{media}(c) - \min(c)$ para eliminar sesgo de escala; desempate por menor costo mínimo y mayor cantidad asignable. |
| **Heurística Reducida `v3` *(mejorada)*** | **Reducción de matriz** por filas y columnas + oportunidad promedio en una sola pasada *row-major*. |
| **Óptimo Global (`MODI`)** | Refinamiento exacto *u–v* partiendo de `v3` con árbol generador (DSU + BFS incremental) que garantiza **100 % óptimo global**. |

## Resultados reales de benchmark (`seed=42`)

### 100 instancias aleatorias `8x8` (`--benchmark 100 --size 8x8 --seed 42`)

```text
Metodo                          Gap Prom.    Gap Max.    % Optimo  Tiempo Prom(us)
-----------------------------------------------------------------------------------
Optimo Global (MODI)                0.00%       0.00%      100.0%              7.64
Heuristica Reducida v3              9.85%      40.10%        0.0%              3.86
Aproximacion de Vogel (VAM)         9.85%      49.16%        0.0%              5.57
Heuristica Oportunidad v2          12.75%      36.75%        0.0%              5.71
Costo Minimo                       28.33%     106.07%        0.0%              1.95
Heuristica Promedio v1             34.30%     184.30%        0.0%              4.07
Esquina Noroeste                  201.34%     495.43%        0.0%              0.39
```

### 100 instancias aleatorias `12x12` (`--benchmark 100 --size 12x12 --seed 42`)

```text
Metodo                          Gap Prom.    Gap Max.    % Optimo  Tiempo Prom(us)
-----------------------------------------------------------------------------------
Optimo Global (MODI)                0.00%       0.00%      100.0%             16.81
Aproximacion de Vogel (VAM)        17.15%      65.06%        0.0%             13.32
Heuristica Reducida v3             17.71%      49.86%        0.0%              8.55
Heuristica Oportunidad v2          20.57%      55.10%        0.0%             14.29
Costo Minimo                       38.16%     104.60%        0.0%              4.32
Heuristica Promedio v1             40.96%     138.46%        0.0%              9.07
Esquina Noroeste                  315.42%     628.22%        0.0%              0.77
```

### 50 instancias aleatorias `30x30` (`--benchmark 50 --size 30x30 --seed 42`)

```text
Metodo                          Gap Prom.    Gap Max.    % Optimo  Tiempo Prom(us)
-----------------------------------------------------------------------------------
Optimo Global (MODI)                0.00%       0.00%      100.0%            121.12
Aproximacion de Vogel (VAM)        29.77%      80.06%        0.0%             96.66
Heuristica Oportunidad v2          36.55%      66.46%        0.0%            102.37
Heuristica Reducida v3             37.65%      69.34%        0.0%             55.24
Costo Minimo                       71.78%     109.77%        0.0%             33.39
Heuristica Promedio v1             71.78%     125.20%        0.0%             61.93
Esquina Noroeste                  776.23%    1220.35%        0.0%              1.67
```

### Hallazgos clave
- **Calidad (`8x8`):** `v3` baja el gap promedio de **`34.30%` (`v1`) → `12.75%` (`v2`) → `9.85%` (`v3`)**, iguala a Vogel en promedio y logra un **peor caso 9 pp mejor** (`40.10%` vs `49.16%`).
- **Velocidad:** `v3` es **más rápida que Vogel en todos los tamaños** (`3.86` vs `5.57 µs` en `8x8`; `8.55` vs `13.32 µs` en `12x12`; `55.24` vs `96.66 µs` en `30x30`) e incluso más rápida que la `v1` original.
- **Optimalidad exacta:** `v3 + MODI` alcanza **100.0 % Óptimo Global (`0.00%` gap)** en solo **`7.64 µs`** (`8x8`), **`16.81 µs`** (`12x12`) y **`121.12 µs`** (`30x30`).

## Optimizaciones de rendimiento aplicadas

- **Matrices planas 1D contiguas** (`std::vector<int>` / `std::vector<uint8_t>`) en `v3` y `MODI` para mejor localidad de caché L1.
- **Una sola pasada *row-major*** en `v3` usando listas compactas de filas y columnas activas.
- **Cero reservas dinámicas en el bucle de pivotes de `MODI`:** cola BFS fija reutilizable y actualización incremental de la lista de adyacencia del árbol básico.

## Estructura del proyecto

```text
problema-transporte-heuristica/
├── .github/workflows/ci.yml        # Compilación estricta (-Werror), tests y benchmark en CI
├── include/
│   └── transporte.hpp              # API pública (Instancia, Resultado, solvers, MODI, benchmark)
├── src/
│   ├── transporte.cpp              # Implementación C++17 optimizada
│   └── main.cpp                    # CLI (--file, --verbose, --benchmark, --size, --seed, --help)
├── tests/
│   └── test_transporte.cpp         # 49 pruebas (factibilidad, degeneración e invariancia MODI)
├── examples/
│   ├── ejemplo_3x3.txt
│   ├── ejemplo_desbalanceado.txt
│   └── ejemplo_4x4.txt
├── .gitignore
├── LICENSE
└── README.md
```

## Compilación y uso

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude src/transporte.cpp src/main.cpp -o transporte
```

```bash
# Resolver una instancia desde archivo
./transporte --file examples/ejemplo_3x3.txt
./transporte --file examples/ejemplo_desbalanceado.txt --verbose

# Ejecutar benchmark estadístico reproducible
./transporte --benchmark 100 --size 8x8 --seed 42
./transporte --benchmark 100 --size 12x12 --seed 42
./transporte --benchmark 50 --size 30x30 --seed 42

# Modo interactivo
./transporte
```

## Pruebas unitarias

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude src/transporte.cpp tests/test_transporte.cpp -o test_transporte
./test_transporte
```

Verifica **invariancia exacta de optimalidad MODI** (`MODI(EN) == MODI(VAM) == MODI(v2) == MODI(v3)`), casos desbalanceados, caso degenerado `2x2`, borde `1x1`, `4x4`, **25 instancias aleatorias** (`5x5` y `7x7`) y el motor de benchmark (**49 pasaron, 0 fallaron**).

## Licencia

Distribuido bajo la licencia [MIT](LICENSE).
