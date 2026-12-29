#include "transporte.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <ostream>
#include <sstream>
#include <utility>

namespace transporte {
namespace {

using Clock = std::chrono::steady_clock;

double elapsedUs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::micro>(end - start).count();
}

void calcularTotales(const Instancia& bal, Resultado& res) {
    long long costo = 0;
    long long unidades = 0;
    for (int i = 0; i < bal.filas; ++i) {
        for (int j = 0; j < bal.cols; ++j) {
            unidades += res.asignacion[i][j];
            costo += static_cast<long long>(res.asignacion[i][j]) * bal.costos[i][j];
        }
    }
    res.costoTotal = costo;
    res.unidades = unidades;
}

bool hayActivas(const std::vector<bool>& filaActiva, const std::vector<bool>& colActiva) {
    bool f = std::any_of(filaActiva.begin(), filaActiva.end(), [](bool v) { return v; });
    bool c = std::any_of(colActiva.begin(), colActiva.end(), [](bool v) { return v; });
    return f && c;
}

struct DSU {
    std::vector<int> parent;
    std::vector<int> rank;

    explicit DSU(int n) : parent(n), rank(n, 0) {
        std::iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (rank[a] < rank[b]) std::swap(a, b);
        parent[b] = a;
        if (rank[a] == rank[b]) ++rank[a];
        return true;
    }
};

}  // namespace

bool leerInstancia(std::istream& in, Instancia& inst, std::string& error, bool interactivo) {
    inst = Instancia{};

    if (interactivo) {
        std::cout << "Ingrese numero de origenes (filas): ";
    }
    if (!(in >> inst.filas) || inst.filas <= 0) {
        error = "El numero de origenes debe ser un entero positivo.";
        return false;
    }

    if (interactivo) {
        std::cout << "Ingrese numero de destinos (columnas): ";
    }
    if (!(in >> inst.cols) || inst.cols <= 0) {
        error = "El numero de destinos debe ser un entero positivo.";
        return false;
    }

    inst.costos.assign(inst.filas, std::vector<int>(inst.cols, 0));
    inst.oferta.assign(inst.filas, 0);
    inst.demanda.assign(inst.cols, 0);

    if (interactivo) {
        std::cout << "Ingrese la matriz de costos (" << inst.filas << "x" << inst.cols << "):\n";
    }
    for (int i = 0; i < inst.filas; ++i) {
        for (int j = 0; j < inst.cols; ++j) {
            if (!(in >> inst.costos[i][j]) || inst.costos[i][j] < 0) {
                error = "Costo invalido en la matriz (se esperan enteros >= 0).";
                return false;
            }
        }
    }

    if (interactivo) {
        std::cout << "Ingrese las ofertas (" << inst.filas << " valores):\n";
    }
    for (int i = 0; i < inst.filas; ++i) {
        if (!(in >> inst.oferta[i]) || inst.oferta[i] < 0) {
            error = "Oferta invalida (se esperan enteros >= 0).";
            return false;
        }
    }

    if (interactivo) {
        std::cout << "Ingrese las demandas (" << inst.cols << " valores):\n";
    }
    for (int j = 0; j < inst.cols; ++j) {
        if (!(in >> inst.demanda[j]) || inst.demanda[j] < 0) {
            error = "Demanda invalida (se esperan enteros >= 0).";
            return false;
        }
    }

    return true;
}

Instancia balancear(const Instancia& orig) {
    Instancia bal = orig;
    bal.fueBalanceado = false;
    bal.tieneOrigenFicticio = false;
    bal.tieneDestinoFicticio = false;

    long long totalOferta = std::accumulate(bal.oferta.begin(), bal.oferta.end(), 0LL);
    long long totalDemanda = std::accumulate(bal.demanda.begin(), bal.demanda.end(), 0LL);

    if (totalOferta == totalDemanda) {
        return bal;
    }

    bal.fueBalanceado = true;
    if (totalOferta < totalDemanda) {
        int diff = static_cast<int>(totalDemanda - totalOferta);
        bal.costos.emplace_back(bal.cols, 0);
        bal.oferta.push_back(diff);
        bal.filas += 1;
        bal.tieneOrigenFicticio = true;
    } else {
        int diff = static_cast<int>(totalOferta - totalDemanda);
        for (int i = 0; i < bal.filas; ++i) {
            bal.costos[i].push_back(0);
        }
        bal.demanda.push_back(diff);
        bal.cols += 1;
        bal.tieneDestinoFicticio = true;
    }

    return bal;
}

Resultado resolverEsquinaNoroeste(const Instancia& bal) {
    auto start = Clock::now();

    Resultado res;
    res.metodo = "Esquina Noroeste";
    res.asignacion.assign(bal.filas, std::vector<int>(bal.cols, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;

    int i = 0;
    int j = 0;
    while (i < bal.filas && j < bal.cols) {
        if (oferta[i] == 0) {
            ++i;
            continue;
        }
        if (demanda[j] == 0) {
            ++j;
            continue;
        }
        int qty = std::min(oferta[i], demanda[j]);
        res.asignacion[i][j] = qty;
        oferta[i] -= qty;
        demanda[j] -= qty;

        if (oferta[i] == 0) ++i;
        if (demanda[j] == 0) ++j;
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado resolverCostoMinimo(const Instancia& bal) {
    auto start = Clock::now();

    Resultado res;
    res.metodo = "Costo Minimo";
    res.asignacion.assign(bal.filas, std::vector<int>(bal.cols, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;
    std::vector<bool> filaActiva(bal.filas, true);
    std::vector<bool> colActiva(bal.cols, true);

    for (int i = 0; i < bal.filas; ++i) {
        if (oferta[i] == 0) filaActiva[i] = false;
    }
    for (int j = 0; j < bal.cols; ++j) {
        if (demanda[j] == 0) colActiva[j] = false;
    }

    while (hayActivas(filaActiva, colActiva)) {
        int bestI = -1;
        int bestJ = -1;
        int minCosto = std::numeric_limits<int>::max();

        for (int i = 0; i < bal.filas; ++i) {
            if (!filaActiva[i]) continue;
            for (int j = 0; j < bal.cols; ++j) {
                if (!colActiva[j]) continue;
                if (bal.costos[i][j] < minCosto) {
                    minCosto = bal.costos[i][j];
                    bestI = i;
                    bestJ = j;
                }
            }
        }

        if (bestI == -1 || bestJ == -1) break;

        int qty = std::min(oferta[bestI], demanda[bestJ]);
        res.asignacion[bestI][bestJ] = qty;
        oferta[bestI] -= qty;
        demanda[bestJ] -= qty;

        if (oferta[bestI] == 0) filaActiva[bestI] = false;
        if (demanda[bestJ] == 0) colActiva[bestJ] = false;
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado resolverVogel(const Instancia& bal) {
    auto start = Clock::now();

    Resultado res;
    res.metodo = "Aproximacion de Vogel (VAM)";
    res.asignacion.assign(bal.filas, std::vector<int>(bal.cols, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;
    std::vector<bool> filaActiva(bal.filas, true);
    std::vector<bool> colActiva(bal.cols, true);

    for (int i = 0; i < bal.filas; ++i) {
        if (oferta[i] == 0) filaActiva[i] = false;
    }
    for (int j = 0; j < bal.cols; ++j) {
        if (demanda[j] == 0) colActiva[j] = false;
    }

    auto penalizacionLinea = [](const std::vector<int>& vals) -> int {
        if (vals.empty()) return -1;
        if (vals.size() == 1) return vals[0];
        int min1 = std::numeric_limits<int>::max();
        int min2 = std::numeric_limits<int>::max();
        for (int v : vals) {
            if (v < min1) {
                min2 = min1;
                min1 = v;
            } else if (v < min2) {
                min2 = v;
            }
        }
        return min2 - min1;
    };

    std::vector<int> buffer;
    while (hayActivas(filaActiva, colActiva)) {
        int maxPen = -1;
        bool esFila = true;
        int idxSel = -1;

        for (int i = 0; i < bal.filas; ++i) {
            if (!filaActiva[i]) continue;
            buffer.clear();
            for (int j = 0; j < bal.cols; ++j) {
                if (colActiva[j]) buffer.push_back(bal.costos[i][j]);
            }
            int pen = penalizacionLinea(buffer);
            if (pen > maxPen) {
                maxPen = pen;
                esFila = true;
                idxSel = i;
            }
        }

        for (int j = 0; j < bal.cols; ++j) {
            if (!colActiva[j]) continue;
            buffer.clear();
            for (int i = 0; i < bal.filas; ++i) {
                if (filaActiva[i]) buffer.push_back(bal.costos[i][j]);
            }
            int pen = penalizacionLinea(buffer);
            if (pen > maxPen) {
                maxPen = pen;
                esFila = false;
                idxSel = j;
            }
        }

        if (idxSel == -1) break;

        int filaSel = -1;
        int colSel = -1;
        int menor = std::numeric_limits<int>::max();

        if (esFila) {
            filaSel = idxSel;
            for (int j = 0; j < bal.cols; ++j) {
                if (colActiva[j] && bal.costos[filaSel][j] < menor) {
                    menor = bal.costos[filaSel][j];
                    colSel = j;
                }
            }
        } else {
            colSel = idxSel;
            for (int i = 0; i < bal.filas; ++i) {
                if (filaActiva[i] && bal.costos[i][colSel] < menor) {
                    menor = bal.costos[i][colSel];
                    filaSel = i;
                }
            }
        }

        if (filaSel == -1 || colSel == -1) break;

        int qty = std::min(oferta[filaSel], demanda[colSel]);
        res.asignacion[filaSel][colSel] = qty;
        oferta[filaSel] -= qty;
        demanda[colSel] -= qty;

        if (oferta[filaSel] == 0) filaActiva[filaSel] = false;
        if (demanda[colSel] == 0) colActiva[colSel] = false;
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado resolverHeuristicaPromedio(const Instancia& bal, std::ostream* traza) {
    auto start = Clock::now();

    Resultado res;
    res.metodo = "Heuristica Promedio v1";
    res.asignacion.assign(bal.filas, std::vector<int>(bal.cols, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;
    std::vector<bool> filaActiva(bal.filas, true);
    std::vector<bool> colActiva(bal.cols, true);

    for (int i = 0; i < bal.filas; ++i) {
        if (oferta[i] == 0) filaActiva[i] = false;
    }
    for (int j = 0; j < bal.cols; ++j) {
        if (demanda[j] == 0) colActiva[j] = false;
    }

    if (traza) {
        *traza << std::fixed << std::setprecision(2);
    }

    while (hayActivas(filaActiva, colActiva)) {
        double maxPen = -std::numeric_limits<double>::infinity();
        bool esFila = true;
        int idxSel = -1;

        for (int i = 0; i < bal.filas; ++i) {
            if (!filaActiva[i]) continue;
            int minCosto = std::numeric_limits<int>::max();
            int maxCosto = std::numeric_limits<int>::min();
            for (int j = 0; j < bal.cols; ++j) {
                if (colActiva[j]) {
                    minCosto = std::min(minCosto, bal.costos[i][j]);
                    maxCosto = std::max(maxCosto, bal.costos[i][j]);
                }
            }
            double pen = (minCosto + maxCosto) / 2.0;
            if (traza) {
                *traza << "Penalizacion fila " << (i + 1) << ": " << pen << "\n";
            }
            if (pen > maxPen) {
                maxPen = pen;
                esFila = true;
                idxSel = i;
            }
        }

        for (int j = 0; j < bal.cols; ++j) {
            if (!colActiva[j]) continue;
            int minCosto = std::numeric_limits<int>::max();
            int maxCosto = std::numeric_limits<int>::min();
            for (int i = 0; i < bal.filas; ++i) {
                if (filaActiva[i]) {
                    minCosto = std::min(minCosto, bal.costos[i][j]);
                    maxCosto = std::max(maxCosto, bal.costos[i][j]);
                }
            }
            double pen = (minCosto + maxCosto) / 2.0;
            if (traza) {
                *traza << "Penalizacion columna " << (j + 1) << ": " << pen << "\n";
            }
            if (pen > maxPen) {
                maxPen = pen;
                esFila = false;
                idxSel = j;
            }
        }

        if (idxSel == -1) break;

        if (traza) {
            *traza << "Penalizacion seleccionada: " << (esFila ? "Fila " : "Columna ")
                   << (idxSel + 1) << " con valor " << maxPen << "\n";
        }

        int filaSel = -1;
        int colSel = -1;
        int menor = std::numeric_limits<int>::max();

        if (esFila) {
            filaSel = idxSel;
            for (int j = 0; j < bal.cols; ++j) {
                if (colActiva[j] && bal.costos[filaSel][j] < menor) {
                    menor = bal.costos[filaSel][j];
                    colSel = j;
                }
            }
        } else {
            colSel = idxSel;
            for (int i = 0; i < bal.filas; ++i) {
                if (filaActiva[i] && bal.costos[i][colSel] < menor) {
                    menor = bal.costos[i][colSel];
                    filaSel = i;
                }
            }
        }

        if (filaSel == -1 || colSel == -1) break;

        int qty = std::min(oferta[filaSel], demanda[colSel]);
        res.asignacion[filaSel][colSel] = qty;

        if (traza) {
            *traza << "Asignar " << qty << " a celda (" << (filaSel + 1) << "," << (colSel + 1)
                   << ") con costo " << bal.costos[filaSel][colSel] << "\n\n";
        }

        oferta[filaSel] -= qty;
        demanda[colSel] -= qty;

        if (oferta[filaSel] == 0) filaActiva[filaSel] = false;
        if (demanda[colSel] == 0) colActiva[colSel] = false;
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado resolverHeuristicaOportunidad(const Instancia& bal, std::ostream* traza) {
    auto start = Clock::now();

    Resultado res;
    res.metodo = "Heuristica Oportunidad v2";
    res.asignacion.assign(bal.filas, std::vector<int>(bal.cols, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;
    std::vector<bool> filaActiva(bal.filas, true);
    std::vector<bool> colActiva(bal.cols, true);

    for (int i = 0; i < bal.filas; ++i) {
        if (oferta[i] == 0) filaActiva[i] = false;
    }
    for (int j = 0; j < bal.cols; ++j) {
        if (demanda[j] == 0) colActiva[j] = false;
    }

    if (traza) {
        *traza << std::fixed << std::setprecision(2);
    }

    constexpr double kEps = 1e-9;

    while (hayActivas(filaActiva, colActiva)) {
        double bestPen = -std::numeric_limits<double>::infinity();
        int bestMinCosto = std::numeric_limits<int>::max();
        int bestQty = -1;
        int bestI = -1;
        int bestJ = -1;
        bool bestEsFila = true;

        auto considerar = [&](double pen, int minCosto, int qty, int iSel, int jSel, bool esFila) {
            bool mejor = false;
            if (pen > bestPen + kEps) {
                mejor = true;
            } else if (std::fabs(pen - bestPen) <= kEps) {
                if (minCosto < bestMinCosto) {
                    mejor = true;
                } else if (minCosto == bestMinCosto && qty > bestQty) {
                    mejor = true;
                }
            }
            if (mejor) {
                bestPen = pen;
                bestMinCosto = minCosto;
                bestQty = qty;
                bestI = iSel;
                bestJ = jSel;
                bestEsFila = esFila;
            }
        };

        for (int i = 0; i < bal.filas; ++i) {
            if (!filaActiva[i]) continue;
            long long suma = 0;
            int cnt = 0;
            int minCosto = std::numeric_limits<int>::max();
            int candJ = -1;
            int candQty = -1;

            for (int j = 0; j < bal.cols; ++j) {
                if (!colActiva[j]) continue;
                int c = bal.costos[i][j];
                suma += c;
                ++cnt;
                int q = std::min(oferta[i], demanda[j]);
                if (c < minCosto || (c == minCosto && q > candQty)) {
                    minCosto = c;
                    candJ = j;
                    candQty = q;
                }
            }
            if (cnt == 0) continue;
            double media = static_cast<double>(suma) / static_cast<double>(cnt);
            double pen = media - static_cast<double>(minCosto);
            if (traza) {
                *traza << "Oportunidad fila " << (i + 1) << ": " << pen
                       << " (min=" << minCosto << ", media=" << media << ")\n";
            }
            considerar(pen, minCosto, candQty, i, candJ, true);
        }

        for (int j = 0; j < bal.cols; ++j) {
            if (!colActiva[j]) continue;
            long long suma = 0;
            int cnt = 0;
            int minCosto = std::numeric_limits<int>::max();
            int candI = -1;
            int candQty = -1;

            for (int i = 0; i < bal.filas; ++i) {
                if (!filaActiva[i]) continue;
                int c = bal.costos[i][j];
                suma += c;
                ++cnt;
                int q = std::min(oferta[i], demanda[j]);
                if (c < minCosto || (c == minCosto && q > candQty)) {
                    minCosto = c;
                    candI = i;
                    candQty = q;
                }
            }
            if (cnt == 0) continue;
            double media = static_cast<double>(suma) / static_cast<double>(cnt);
            double pen = media - static_cast<double>(minCosto);
            if (traza) {
                *traza << "Oportunidad columna " << (j + 1) << ": " << pen
                       << " (min=" << minCosto << ", media=" << media << ")\n";
            }
            considerar(pen, minCosto, candQty, candI, j, false);
        }

        if (bestI == -1 || bestJ == -1) break;

        if (traza) {
            *traza << "Seleccion: " << (bestEsFila ? "Fila " : "Columna ")
                   << ((bestEsFila ? bestI : bestJ) + 1)
                   << " (oportunidad=" << bestPen << ", min=" << bestMinCosto << ") -> Asignar "
                   << bestQty << " a (" << (bestI + 1) << "," << (bestJ + 1) << ")\n\n";
        }

        res.asignacion[bestI][bestJ] = bestQty;
        oferta[bestI] -= bestQty;
        demanda[bestJ] -= bestQty;

        if (oferta[bestI] == 0) filaActiva[bestI] = false;
        if (demanda[bestJ] == 0) colActiva[bestJ] = false;
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado resolverHeuristicaReducida(const Instancia& bal, std::ostream* traza) {
    auto start = Clock::now();

    const int m = bal.filas;
    const int n = bal.cols;
    const int totalCells = m * n;

    Resultado res;
    res.metodo = "Heuristica Reducida v3";
    res.asignacion.assign(m, std::vector<int>(n, 0));

    std::vector<int> oferta = bal.oferta;
    std::vector<int> demanda = bal.demanda;

    std::vector<int> actFilas;
    actFilas.reserve(m);
    for (int i = 0; i < m; ++i) {
        if (oferta[i] > 0) actFilas.push_back(i);
    }
    std::vector<int> actCols;
    actCols.reserve(n);
    for (int j = 0; j < n; ++j) {
        if (demanda[j] > 0) actCols.push_back(j);
    }

    // Matrices planas 1D contiguas en memoria (amigables con caché L1).
    std::vector<int> orig(totalCells);
    std::vector<int> red(totalCells);
    for (int i = 0; i < m; ++i) {
        const int off = i * n;
        for (int j = 0; j < n; ++j) {
            int c = bal.costos[i][j];
            orig[off + j] = c;
            red[off + j] = c;
        }
    }

    // Paso 1: Reducción inicial por filas y luego por columnas (invariante del óptimo).
    for (int i : actFilas) {
        const int off = i * n;
        int minFila = std::numeric_limits<int>::max();
        for (int j : actCols) {
            int c = red[off + j];
            if (c < minFila) minFila = c;
        }
        if (minFila > 0 && minFila < std::numeric_limits<int>::max()) {
            for (int j : actCols) {
                red[off + j] -= minFila;
            }
        }
    }

    std::vector<int> colMin(n, std::numeric_limits<int>::max());
    for (int i : actFilas) {
        const int off = i * n;
        for (int j : actCols) {
            int c = red[off + j];
            if (c < colMin[j]) colMin[j] = c;
        }
    }
    for (int i : actFilas) {
        const int off = i * n;
        for (int j : actCols) {
            int mc = colMin[j];
            if (mc > 0 && mc < std::numeric_limits<int>::max()) {
                red[off + j] -= mc;
            }
        }
    }

    if (traza) {
        *traza << std::fixed << std::setprecision(2);
    }

    constexpr double kEps = 1e-9;

    // Buffers reutilizables para una sola pasada row-major por iteración.
    std::vector<long long> colSuma(n, 0);
    std::vector<int> colMinRed(n, 0);
    std::vector<int> colOrigCost(n, 0);
    std::vector<int> colCandI(n, -1);
    std::vector<int> colCandQty(n, -1);

    // Paso 2: Asignación guiada por oportunidad sobre la matriz reducida.
    while (!actFilas.empty() && !actCols.empty()) {
        double bestPen = -std::numeric_limits<double>::infinity();
        int bestMinRed = std::numeric_limits<int>::max();
        int bestOrigCost = std::numeric_limits<int>::max();
        int bestQty = -1;
        int bestI = -1;
        int bestJ = -1;
        int bestRowPos = -1;
        int bestColPos = -1;
        bool bestEsFila = true;

        auto considerar = [&](double pen, int minRed, int origCost, int qty,
                              int iSel, int jSel, bool esFila) {
            bool mejor = false;
            if (pen > bestPen + kEps) {
                mejor = true;
            } else if (std::fabs(pen - bestPen) <= kEps) {
                if (minRed < bestMinRed) {
                    mejor = true;
                } else if (minRed == bestMinRed) {
                    if (origCost < bestOrigCost) {
                        mejor = true;
                    } else if (origCost == bestOrigCost && qty > bestQty) {
                        mejor = true;
                    }
                }
            }
            if (mejor) {
                bestPen = pen;
                bestMinRed = minRed;
                bestOrigCost = origCost;
                bestQty = qty;
                bestI = iSel;
                bestJ = jSel;
                bestEsFila = esFila;
            }
        };

        for (int j : actCols) {
            colSuma[j] = 0;
            colMinRed[j] = std::numeric_limits<int>::max();
            colOrigCost[j] = std::numeric_limits<int>::max();
            colCandI[j] = -1;
            colCandQty[j] = -1;
        }

        const int nActCols = static_cast<int>(actCols.size());
        const int nActFilas = static_cast<int>(actFilas.size());
        const double invCols = 1.0 / static_cast<double>(nActCols);
        const double invFilas = 1.0 / static_cast<double>(nActFilas);

        // Una sola pasada secuencial row-major calcula filas y columnas activas a la vez.
        for (int i : actFilas) {
            const int off = i * n;
            const int ofi = oferta[i];

            long long rowSuma = 0;
            int rowMinRed = std::numeric_limits<int>::max();
            int rowOrigCost = std::numeric_limits<int>::max();
            int rowCandJ = -1;
            int rowCandQty = -1;

            for (int j : actCols) {
                const int idx = off + j;
                const int cr = red[idx];
                const int co = orig[idx];
                const int q = (ofi < demanda[j]) ? ofi : demanda[j];

                rowSuma += cr;
                if (cr < rowMinRed ||
                    (cr == rowMinRed && (co < rowOrigCost || (co == rowOrigCost && q > rowCandQty)))) {
                    rowMinRed = cr;
                    rowOrigCost = co;
                    rowCandJ = j;
                    rowCandQty = q;
                }

                colSuma[j] += cr;
                if (cr < colMinRed[j] ||
                    (cr == colMinRed[j] && (co < colOrigCost[j] || (co == colOrigCost[j] && q > colCandQty[j])))) {
                    colMinRed[j] = cr;
                    colOrigCost[j] = co;
                    colCandI[j] = i;
                    colCandQty[j] = q;
                }
            }

            double media = static_cast<double>(rowSuma) * invCols;
            double pen = media - static_cast<double>(rowMinRed);
            if (traza) {
                *traza << "Reducida fila " << (i + 1) << ": op=" << pen
                       << " (minRed=" << rowMinRed << ", media=" << media << ")\n";
            }
            considerar(pen, rowMinRed, rowOrigCost, rowCandQty, i, rowCandJ, true);
        }

        for (int j : actCols) {
            double media = static_cast<double>(colSuma[j]) * invFilas;
            double pen = media - static_cast<double>(colMinRed[j]);
            if (traza) {
                *traza << "Reducida columna " << (j + 1) << ": op=" << pen
                       << " (minRed=" << colMinRed[j] << ", media=" << media << ")\n";
            }
            considerar(pen, colMinRed[j], colOrigCost[j], colCandQty[j], colCandI[j], j, false);
        }

        if (bestI == -1 || bestJ == -1) break;

        if (traza) {
            *traza << "Seleccion: " << (bestEsFila ? "Fila " : "Columna ")
                   << ((bestEsFila ? bestI : bestJ) + 1)
                   << " (op=" << bestPen << ", minRed=" << bestMinRed
                   << ", costo=" << bestOrigCost << ") -> Asignar "
                   << bestQty << " a (" << (bestI + 1) << "," << (bestJ + 1) << ")\n\n";
        }

        res.asignacion[bestI][bestJ] = bestQty;
        oferta[bestI] -= bestQty;
        demanda[bestJ] -= bestQty;

        if (oferta[bestI] == 0) {
            for (int k = 0; k < nActFilas; ++k) {
                if (actFilas[k] == bestI) {
                    bestRowPos = k;
                    break;
                }
            }
            if (bestRowPos != -1) actFilas.erase(actFilas.begin() + bestRowPos);
        }
        if (demanda[bestJ] == 0) {
            for (int k = 0; k < nActCols; ++k) {
                if (actCols[k] == bestJ) {
                    bestColPos = k;
                    break;
                }
            }
            if (bestColPos != -1) actCols.erase(actCols.begin() + bestColPos);
        }
    }

    calcularTotales(bal, res);
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

Resultado optimizarMODI(const Instancia& bal, const Resultado& inicial) {
    auto start = Clock::now();

    const int m = bal.filas;
    const int n = bal.cols;
    const int totalCells = m * n;
    const int totalNodos = m + n;
    const int targetBasicas = totalNodos - 1;

    Resultado res;
    res.metodo = "Optimo Global (MODI)";

    // Estructuras planas 1D contiguas (una sola reserva por arreglo).
    std::vector<int> costosFlat(totalCells);
    std::vector<int> asigFlat(totalCells);
    for (int i = 0; i < m; ++i) {
        const int off = i * n;
        for (int j = 0; j < n; ++j) {
            costosFlat[off + j] = bal.costos[i][j];
            asigFlat[off + j] = inicial.asignacion[i][j];
        }
    }

    std::vector<uint8_t> esBasica(totalCells, 0);
    std::vector<std::vector<int>> adj(totalNodos);
    for (int k = 0; k < totalNodos; ++k) adj[k].reserve(4);

    DSU dsu(totalNodos);
    int basicasCount = 0;

    auto addEdge = [&](int r, int c) {
        esBasica[r * n + c] = 1;
        adj[r].push_back(m + c);
        adj[m + c].push_back(r);
    };

    auto removeEdge = [&](int r, int c) {
        esBasica[r * n + c] = 0;
        auto& lr = adj[r];
        for (size_t k = 0; k < lr.size(); ++k) {
            if (lr[k] == m + c) {
                lr[k] = lr.back();
                lr.pop_back();
                break;
            }
        }
        auto& lc = adj[m + c];
        for (size_t k = 0; k < lc.size(); ++k) {
            if (lc[k] == r) {
                lc[k] = lc.back();
                lc.pop_back();
                break;
            }
        }
    };

    // 1. Agregar primero todas las celdas con asignación positiva (sin formar ciclos).
    for (int i = 0; i < m; ++i) {
        const int off = i * n;
        for (int j = 0; j < n; ++j) {
            if (asigFlat[off + j] > 0) {
                if (dsu.unite(i, m + j)) {
                    addEdge(i, j);
                    ++basicasCount;
                }
            }
        }
    }

    // 2. Completar la base hasta m + n - 1 aristas (manejo exacto de degeneración).
    if (basicasCount < targetBasicas) {
        struct Celda {
            int costo;
            int i;
            int j;
        };
        std::vector<Celda> candidatas;
        candidatas.reserve(totalCells);
        for (int i = 0; i < m; ++i) {
            const int off = i * n;
            for (int j = 0; j < n; ++j) {
                if (!esBasica[off + j]) {
                    candidatas.push_back({costosFlat[off + j], i, j});
                }
            }
        }
        std::sort(candidatas.begin(), candidatas.end(), [](const Celda& a, const Celda& b) {
            if (a.costo != b.costo) return a.costo < b.costo;
            if (a.i != b.i) return a.i < b.i;
            return a.j < b.j;
        });

        for (const auto& c : candidatas) {
            if (basicasCount == targetBasicas) break;
            if (dsu.unite(c.i, m + c.j)) {
                addEdge(c.i, c.j);
                ++basicasCount;
            }
        }
    }

    // Buffers preasignados fuera del bucle (cero allocations durante los pivotes MODI).
    const int maxIter = totalCells * 20 + 500;
    std::vector<long long> u(m, 0);
    std::vector<long long> v(n, 0);
    std::vector<uint8_t> vis(totalNodos, 0);
    std::vector<int> parent(totalNodos, -1);
    std::vector<int> bfsQueue(totalNodos, 0);
    std::vector<std::pair<int, int>> aristasMas;
    std::vector<std::pair<int, int>> aristasMenos;
    aristasMas.reserve(totalNodos);
    aristasMenos.reserve(totalNodos);

    for (int iter = 0; iter < maxIter; ++iter) {
        // 3. Calcular potenciales u y v mediante BFS sobre el árbol básico incremental.
        std::fill(vis.begin(), vis.end(), 0);
        int head = 0;
        int tail = 0;
        u[0] = 0;
        vis[0] = 1;
        bfsQueue[tail++] = 0;

        while (head < tail) {
            int curr = bfsQueue[head++];
            if (curr < m) {
                const int off = curr * n;
                const long long uCurr = u[curr];
                for (int nxt : adj[curr]) {
                    if (vis[nxt]) continue;
                    vis[nxt] = 1;
                    int col = nxt - m;
                    v[col] = static_cast<long long>(costosFlat[off + col]) - uCurr;
                    bfsQueue[tail++] = nxt;
                }
            } else {
                const int col = curr - m;
                const long long vCol = v[col];
                for (int nxt : adj[curr]) {
                    if (vis[nxt]) continue;
                    vis[nxt] = 1;
                    u[nxt] = static_cast<long long>(costosFlat[nxt * n + col]) - vCol;
                    bfsQueue[tail++] = nxt;
                }
            }
        }

        // 4. Buscar la celda no básica con costo reducido más negativo.
        long long minDelta = 0;
        int enterI = -1;
        int enterJ = -1;
        for (int i = 0; i < m; ++i) {
            const int off = i * n;
            const long long ui = u[i];
            for (int j = 0; j < n; ++j) {
                if (esBasica[off + j]) continue;
                long long delta = static_cast<long long>(costosFlat[off + j]) - (ui + v[j]);
                if (delta < minDelta) {
                    minDelta = delta;
                    enterI = i;
                    enterJ = j;
                }
            }
        }

        if (enterI == -1 || enterJ == -1) {
            break;
        }

        // 5. Encontrar el único camino en el árbol entre enterI y (m + enterJ).
        std::fill(vis.begin(), vis.end(), 0);
        head = 0;
        tail = 0;
        const int src = enterI;
        const int dst = m + enterJ;
        vis[src] = 1;
        parent[src] = -1;
        bfsQueue[tail++] = src;

        while (head < tail && !vis[dst]) {
            int curr = bfsQueue[head++];
            for (int nxt : adj[curr]) {
                if (!vis[nxt]) {
                    vis[nxt] = 1;
                    parent[nxt] = curr;
                    bfsQueue[tail++] = nxt;
                }
            }
        }

        aristasMas.clear();
        aristasMenos.clear();
        aristasMas.emplace_back(enterI, enterJ);

        int curr = dst;
        bool esMenos = true;
        while (curr != src && parent[curr] != -1) {
            int prev = parent[curr];
            int r = (curr < m) ? curr : prev;
            int c = (curr < m) ? (prev - m) : (curr - m);
            if (esMenos) {
                aristasMenos.emplace_back(r, c);
            } else {
                aristasMas.emplace_back(r, c);
            }
            esMenos = !esMenos;
            curr = prev;
        }

        // 6. Calcular theta y actualizar asignaciones + arista básica incrementalmente.
        int theta = std::numeric_limits<int>::max();
        int leaveI = -1;
        int leaveJ = -1;
        for (const auto& cell : aristasMenos) {
            int val = asigFlat[cell.first * n + cell.second];
            if (val < theta) {
                theta = val;
                leaveI = cell.first;
                leaveJ = cell.second;
            }
        }

        if (leaveI == -1 || leaveJ == -1) {
            break;
        }

        for (const auto& cell : aristasMas) {
            asigFlat[cell.first * n + cell.second] += theta;
        }
        for (const auto& cell : aristasMenos) {
            asigFlat[cell.first * n + cell.second] -= theta;
        }

        removeEdge(leaveI, leaveJ);
        addEdge(enterI, enterJ);
        ++res.iteraciones;
    }

    res.asignacion.assign(m, std::vector<int>(n, 0));
    long long costo = 0;
    long long unidades = 0;
    for (int i = 0; i < m; ++i) {
        const int off = i * n;
        for (int j = 0; j < n; ++j) {
            int val = asigFlat[off + j];
            res.asignacion[i][j] = val;
            unidades += val;
            costo += static_cast<long long>(val) * costosFlat[off + j];
        }
    }
    res.costoTotal = costo;
    res.unidades = unidades;
    res.tiempoUs = elapsedUs(start, Clock::now());
    return res;
}

bool validarFactibilidad(const Instancia& bal, const Resultado& res) {
    if (static_cast<int>(res.asignacion.size()) != bal.filas) return false;
    for (int i = 0; i < bal.filas; ++i) {
        if (static_cast<int>(res.asignacion[i].size()) != bal.cols) return false;
    }

    long long costoCalc = 0;
    for (int i = 0; i < bal.filas; ++i) {
        long long sumaFila = 0;
        for (int j = 0; j < bal.cols; ++j) {
            if (res.asignacion[i][j] < 0) return false;
            sumaFila += res.asignacion[i][j];
            costoCalc += static_cast<long long>(res.asignacion[i][j]) * bal.costos[i][j];
        }
        if (sumaFila != bal.oferta[i]) return false;
    }

    for (int j = 0; j < bal.cols; ++j) {
        long long sumaCol = 0;
        for (int i = 0; i < bal.filas; ++i) {
            sumaCol += res.asignacion[i][j];
        }
        if (sumaCol != bal.demanda[j]) return false;
    }

    return costoCalc == res.costoTotal;
}

std::vector<Resultado> compararMetodos(const Instancia& inst, std::ostream* trazaV3) {
    Instancia bal = balancear(inst);
    std::vector<Resultado> resultados;
    resultados.reserve(7);

    Resultado en = resolverEsquinaNoroeste(bal);
    Resultado cm = resolverCostoMinimo(bal);
    Resultado vam = resolverVogel(bal);
    Resultado v1 = resolverHeuristicaPromedio(bal);
    Resultado v2 = resolverHeuristicaOportunidad(bal);
    Resultado v3 = resolverHeuristicaReducida(bal, trazaV3);
    Resultado opt = optimizarMODI(bal, v3);
    // Tiempo end-to-end del solver exacto iniciando desde v3.
    opt.tiempoUs += v3.tiempoUs;

    resultados.push_back(std::move(en));
    resultados.push_back(std::move(cm));
    resultados.push_back(std::move(vam));
    resultados.push_back(std::move(v1));
    resultados.push_back(std::move(v2));
    resultados.push_back(std::move(v3));
    resultados.push_back(std::move(opt));

    std::sort(resultados.begin(), resultados.end(), [](const Resultado& a, const Resultado& b) {
        if (a.costoTotal != b.costoTotal) return a.costoTotal < b.costoTotal;
        bool aModi = (a.metodo == "Optimo Global (MODI)");
        bool bModi = (b.metodo == "Optimo Global (MODI)");
        if (aModi != bModi) return aModi;
        return a.tiempoUs < b.tiempoUs;
    });
    return resultados;
}

Instancia generarInstanciaAleatoria(
    int filas,
    int cols,
    std::mt19937& rng,
    int costoMin,
    int costoMax
) {
    Instancia inst;
    inst.filas = filas;
    inst.cols = cols;
    inst.costos.assign(filas, std::vector<int>(cols, 0));
    inst.oferta.assign(filas, 0);
    inst.demanda.assign(cols, 0);

    std::uniform_int_distribution<int> distCosto(costoMin, costoMax);
    std::uniform_int_distribution<int> distFlujo(5, 40);

    for (int i = 0; i < filas; ++i) {
        for (int j = 0; j < cols; ++j) {
            inst.costos[i][j] = distCosto(rng);
            int flujo = distFlujo(rng);
            inst.oferta[i] += flujo;
            inst.demanda[j] += flujo;
        }
    }

    return inst;
}

std::vector<ResumenMetodoBenchmark> ejecutarBenchmark(
    int numInstancias,
    int filas,
    int cols,
    unsigned int seed
) {
    const std::vector<std::string> nombres = {
        "Esquina Noroeste",
        "Costo Minimo",
        "Aproximacion de Vogel (VAM)",
        "Heuristica Promedio v1",
        "Heuristica Oportunidad v2",
        "Heuristica Reducida v3",
        "Optimo Global (MODI)",
    };

    struct Acc {
        double sumaCosto = 0.0;
        double sumaGap = 0.0;
        double maxGap = 0.0;
        int optimos = 0;
        double sumaTiempoUs = 0.0;
    };
    std::vector<Acc> accs(nombres.size());
    std::mt19937 rng(seed);

    for (int k = 0; k < numInstancias; ++k) {
        Instancia inst = generarInstanciaAleatoria(filas, cols, rng);

        std::vector<Resultado> r;
        r.reserve(7);
        r.push_back(resolverEsquinaNoroeste(inst));
        r.push_back(resolverCostoMinimo(inst));
        r.push_back(resolverVogel(inst));
        r.push_back(resolverHeuristicaPromedio(inst));
        r.push_back(resolverHeuristicaOportunidad(inst));
        Resultado v3 = resolverHeuristicaReducida(inst);
        Resultado opt = optimizarMODI(inst, v3);
        opt.tiempoUs += v3.tiempoUs;
        r.push_back(std::move(v3));
        r.push_back(std::move(opt));

        long long optCosto = r.back().costoTotal;

        for (size_t idx = 0; idx < r.size(); ++idx) {
            double gap = 0.0;
            if (optCosto > 0) {
                gap = (static_cast<double>(r[idx].costoTotal - optCosto) /
                       static_cast<double>(optCosto)) *
                      100.0;
            }
            accs[idx].sumaCosto += static_cast<double>(r[idx].costoTotal);
            accs[idx].sumaGap += gap;
            accs[idx].maxGap = std::max(accs[idx].maxGap, gap);
            if (r[idx].costoTotal == optCosto) {
                ++accs[idx].optimos;
            }
            accs[idx].sumaTiempoUs += r[idx].tiempoUs;
        }
    }

    std::vector<ResumenMetodoBenchmark> resumen;
    resumen.reserve(nombres.size());
    const double nInst = static_cast<double>(numInstancias);
    for (size_t idx = 0; idx < nombres.size(); ++idx) {
        resumen.push_back({
            nombres[idx],
            accs[idx].sumaCosto / nInst,
            accs[idx].sumaGap / nInst,
            accs[idx].maxGap,
            (static_cast<double>(accs[idx].optimos) / nInst) * 100.0,
            accs[idx].sumaTiempoUs / nInst,
        });
    }

    std::sort(resumen.begin(), resumen.end(),
              [](const ResumenMetodoBenchmark& a, const ResumenMetodoBenchmark& b) {
                  if (std::fabs(a.gapPromedioPct - b.gapPromedioPct) > 1e-9) {
                      return a.gapPromedioPct < b.gapPromedioPct;
                  }
                  return a.tiempoPromedioUs < b.tiempoPromedioUs;
              });
    return resumen;
}

void imprimirMatrizCostos(std::ostream& out, const Instancia& inst) {
    out << "Matriz de costos (" << inst.filas << "x" << inst.cols << ")";
    if (inst.tieneOrigenFicticio) {
        out << " [origen ficticio agregado]";
    } else if (inst.tieneDestinoFicticio) {
        out << " [destino ficticio agregado]";
    }
    out << ":\n";

    for (int i = 0; i < inst.filas; ++i) {
        out << "  ";
        for (int j = 0; j < inst.cols; ++j) {
            out << std::setw(5) << inst.costos[i][j];
        }
        out << "  | Oferta: " << inst.oferta[i] << "\n";
    }
    out << "  " << std::string(inst.cols * 5, '-') << "\n  ";
    for (int j = 0; j < inst.cols; ++j) {
        out << std::setw(5) << inst.demanda[j];
    }
    out << "  | Demanda\n";
}

void imprimirAsignacion(std::ostream& out, const Resultado& res) {
    out << "\nAsignacion - " << res.metodo << " (Costo: " << res.costoTotal
        << ", Unidades: " << res.unidades;
    if (res.metodo == "Optimo Global (MODI)") {
        out << ", Pivotes MODI: " << res.iteraciones;
    }
    out << "):\n";
    for (const auto& fila : res.asignacion) {
        out << "  ";
        for (int val : fila) {
            out << std::setw(5) << val;
        }
        out << "\n";
    }
}

void imprimirTablaComparativa(
    std::ostream& out,
    const Instancia& bal,
    const std::vector<Resultado>& resultados
) {
    if (resultados.empty()) return;
    long long optimoCosto = resultados.front().costoTotal;
    for (const auto& r : resultados) {
        if (r.metodo == "Optimo Global (MODI)") {
            optimoCosto = r.costoTotal;
            break;
        }
    }

    out << "\n===============================================================================\n";
    out << "  " << std::left << std::setw(30) << "Metodo"
        << std::right << std::setw(12) << "Costo Total"
        << std::setw(16) << "Gap vs Optimo"
        << std::setw(11) << "Tiempo(us)"
        << "  " << "Factible\n";
    out << "-------------------------------------------------------------------------------\n";

    for (const auto& r : resultados) {
        double gap = 0.0;
        if (optimoCosto > 0) {
            gap = (static_cast<double>(r.costoTotal - optimoCosto) /
                   static_cast<double>(optimoCosto)) *
                  100.0;
        }
        std::ostringstream gapStream;
        gapStream << std::fixed << std::setprecision(2) << gap << "%";

        out << "  " << std::left << std::setw(30) << r.metodo
            << std::right << std::setw(12) << r.costoTotal
            << std::setw(16) << gapStream.str()
            << std::setw(11) << std::fixed << std::setprecision(2) << r.tiempoUs
            << "  " << (validarFactibilidad(bal, r) ? "SI" : "NO") << "\n";
    }
    out << "===============================================================================\n";
}

void imprimirTablaBenchmark(
    std::ostream& out,
    int numInstancias,
    int filas,
    int cols,
    unsigned int seed,
    const std::vector<ResumenMetodoBenchmark>& resumen
) {
    out << "\nBenchmark: " << numInstancias << " instancias aleatorias "
        << filas << "x" << cols << " (seed=" << seed << ")\n";
    out << "=======================================================================================\n";
    out << "  " << std::left << std::setw(29) << "Metodo"
        << std::right << std::setw(12) << "Gap Prom."
        << std::setw(12) << "Gap Max."
        << std::setw(12) << "% Optimo"
        << std::setw(18) << "Tiempo Prom(us)\n";
    out << "---------------------------------------------------------------------------------------\n";

    for (const auto& s : resumen) {
        std::ostringstream gp, gm, po;
        gp << std::fixed << std::setprecision(2) << s.gapPromedioPct << "%";
        gm << std::fixed << std::setprecision(2) << s.maxGapPct << "%";
        po << std::fixed << std::setprecision(1) << s.pctOptimo << "%";

        out << "  " << std::left << std::setw(29) << s.metodo
            << std::right << std::setw(12) << gp.str()
            << std::setw(12) << gm.str()
            << std::setw(12) << po.str()
            << std::setw(18) << std::fixed << std::setprecision(2) << s.tiempoPromedioUs << "\n";
    }
    out << "=======================================================================================\n";
}

}  // namespace transporte
