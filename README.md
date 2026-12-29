# Problema de Transporte — Heurística de Penalización Promedio (C++17)

Implementación en **C++17** de una heurística personalizada (*"Los Dibujitos"*) para obtener una solución básica factible inicial del **Problema de Transporte** balanceado, pensada como base de comparación frente a métodos clásicos como Esquina Noroeste, Costo Mínimo y Aproximación de Vogel (VAM).

## Descripción de la heurística

En cada iteración, mientras existan filas y columnas activas:

1. Para cada fila activa $i$, se calcula su penalización como el promedio entre el costo mínimo y máximo entre las columnas activas:

$$P_{\text{fila}}(i) = \frac{\min_{j \in C_{\text{act}}} c_{ij} + \max_{j \in C_{\text{act}}} c_{ij}}{2}$$

2. De forma análoga, se calcula la penalización para cada columna activa $j$.
3. Se selecciona la fila o columna con la **mayor penalización**.
4. Dentro de ella, se asigna la máxima cantidad posible $\min(\text{oferta}_i, \text{demanda}_j)$ a la celda activa de **menor costo**.
5. Se actualizan oferta y demanda, desactivando las filas o columnas agotadas, hasta completar todas las asignaciones.

## Requisitos

- Compilador compatible con **C++17** (`g++`, `clang++` o MSVC).

## Compilación

```bash
g++ -std=c++17 -Wall -Wextra -O2 problema_transporte.cpp -o problema_transporte
```

## Ejecución

### Modo interactivo

```bash
./problema_transporte
```

### Usando el caso de ejemplo reproducible

Se incluye un ejemplo balanceado `3x3` (total: 235 unidades) en [`examples/ejemplo_3x3.txt`](examples/ejemplo_3x3.txt):

```bash
./problema_transporte < examples/ejemplo_3x3.txt
```

En PowerShell (Windows):

```powershell
Get-Content examples\ejemplo_3x3.txt | .\problema_transporte.exe
```

## Estructura del repositorio

```text
problema-transporte-heuristica/
├── problema_transporte.cpp   # Implementación C++17 (clase ProblemaTransporte con std::vector)
├── examples/
│   └── ejemplo_3x3.txt       # Caso de prueba balanceado 3x3
├── .gitignore
├── LICENSE
└── README.md
```

## Mejoras técnicas

- Gestión automática de memoria con `std::vector` (sin punteros crudos ni fugas de memoria).
- Uso de `std::numeric_limits<int>::max()` / `min()` en lugar de centinelas arbitrarios.
- Visualización de penalizaciones con 2 decimales (`std::fixed`).
- Validación de entrada ante EOF, dimensiones no positivas o valores negativos, y control de casos degenerados.

## Licencia

Distribuido bajo la licencia [MIT](LICENSE).
