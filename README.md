# Problema de Transporte — Solver, MODI y Benchmark en C++17

[![CI](https://github.com/thelimmp/problema-transporte-heuristica/actions/workflows/ci.yml/badge.svg)](https://github.com/thelimmp/problema-transporte-heuristica/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Licencia: MIT](https://img.shields.io/badge/Licencia-MIT-10B981?style=flat-square)

Solver modular, optimizador exacto (**MODI**) y herramienta de benchmark en **C++17** para el **Problema de Transporte**. Compara la evolución de una **heurística propia (`v1` → `v2` → `v3`)** frente a los métodos clásicos y el **óptimo global exacto**, con balanceo automático, optimización de caché L1, manejo de degeneración y **49 pruebas unitarias**.

## Características principales

- **Evolución heurística propia (`v1` → `v2` → `v3`):** reducción de matriz y oportunidad promedio en una sola pasada *row-major*.
- **Optimizador exacto `MODI`:** refinamiento *u–v* partiendo de `v3` con árbol generador (DSU + BFS incremental) que garantiza **100 % óptimo global**.
- **Alto rendimiento en caché L1:** matrices planas 1D contiguas (`std::vector<int>` / `std::vector<uint8_t>`) y **cero reservas dinámicas** en el bucle de pivotes de `MODI`.
- **CLI y benchmark reproducible:** lectura de archivos, modo `--verbose`, modo interactivo y benchmark estadístico configurable (`--size`, `--seed`).

## Evolución de métodos

| Método | Penalización / Criterio |
| :--- | :--- |
| **Esquina Noroeste** | Asigna de arriba-izquierda hacia abajo-derecha sin considerar costos. |
| **Costo Mínimo** | Selecciona iterativamente la celda activa de menor costo unitario. |
| **Aproximación de Vogel (VAM)** | Diferencia entre los dos menores costos de cada fila/columna activa. |
| **Heurística Promedio `v1` *(original)*** | `(min + max) / 2` sobre costos activos; desempate por índice. |
| **Heurística Oportunidad `v2`** | `media(c) - min(c)` para eliminar sesgo de escala; desempate por menor costo mínimo y mayor asignación. |
| **Heurística Reducida `v3` *(mejorada)*** | **Reducción de matriz** por filas y columnas + oportunidad promedio en una sola pasada *row-major*. |
| **Óptimo Global (`MODI`)** | Refinamiento exacto *u–v* sobre `v3` garantizando **0.00 % de gap**. |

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

- **Calidad (`8x8`):** `v3` baja el gap promedio de **`34.30 %` (`v1`) → `12.75 %` (`v2`) → `9.85 %` (`v3`)**, iguala a Vogel y logra un **peor caso 9 pp mejor** (`40.10 %` vs `49.16 %`).
- **Velocidad:** `v3` supera en tiempo a Vogel en todos los tamaños (`3.86` vs `5.57 µs` en `8x8`; `8.55` vs `13.32 µs` en `12x12`; `55.24` vs `96.66 µs` en `30x30`).
- **Optimalidad exacta:** `v3 + MODI` alcanza **100.0 % óptimo global** en solo **`7.64 µs`** (`8x8`), **`16.81 µs`** (`12x12`) y **`121.12 µs`** (`30x30`).

## Inicio rápido

```bash
git clone https://github.com/thelimmp/problema-transporte-heuristica.git
cd problema-transporte-heuristica
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude src/transporte.cpp src/main.cpp -o transporte

# Resolver instancias desde archivo
./transporte --file examples/ejemplo_3x3.txt
./transporte --file examples/ejemplo_desbalanceado.txt --verbose

# Ejecutar benchmark reproducible
./transporte --benchmark 100 --size 8x8 --seed 42
```

## Pruebas y CI

```bash
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude src/transporte.cpp tests/test_transporte.cpp -o test_transporte
./test_transporte
```

Ejecuta **49 pruebas unitarias** verificando invariancia exacta `MODI(EN) == MODI(VAM) == MODI(v2) == MODI(v3)`, casos desbalanceados, degenerado `2x2`, borde `1x1`, `4x4`, 25 instancias aleatorias y el motor de benchmark. GitHub Actions (`.github/workflows/ci.yml`) compila con `-Werror`, corre las pruebas y ejecuta el benchmark en cada push.

## Estructura del proyecto

```text
problema-transporte-heuristica/
├── .github/workflows/ci.yml   # Compilación -Werror, tests y benchmark en CI
├── include/transporte.hpp     # API pública (Instancia, Resultado, solvers, MODI)
├── src/                       # Implementación C++17 optimizada y CLI
├── tests/test_transporte.cpp  # 49 pruebas unitarias
├── examples/                  # Instancias de ejemplo (3x3, desbalanceado, 4x4)
├── LICENSE
└── README.md
```

## Autor y Licencia

Desarrollado por **Andersson C.** ([@thelimmp](https://github.com/thelimmp)).  
Distribuido bajo la licencia [MIT](LICENSE).
