#ifndef TRANSPORTE_HPP
#define TRANSPORTE_HPP

#include <iosfwd>
#include <random>
#include <string>
#include <vector>

namespace transporte {

struct Instancia {
    int filas = 0;
    int cols = 0;
    std::vector<std::vector<int>> costos;
    std::vector<int> oferta;
    std::vector<int> demanda;
    bool fueBalanceado = false;
    bool tieneOrigenFicticio = false;
    bool tieneDestinoFicticio = false;
};

struct Resultado {
    std::string metodo;
    std::vector<std::vector<int>> asignacion;
    long long costoTotal = 0;
    long long unidades = 0;
    double tiempoUs = 0.0;
    int iteraciones = 0;
};

struct ResumenMetodoBenchmark {
    std::string metodo;
    double costoPromedio = 0.0;
    double gapPromedioPct = 0.0;
    double maxGapPct = 0.0;
    double pctOptimo = 0.0;
    double tiempoPromedioUs = 0.0;
};

// Lee una instancia desde un flujo de entrada.
// Si interactivo == true, imprime mensajes de ayuda para consola.
bool leerInstancia(std::istream& in, Instancia& inst, std::string& error, bool interactivo = false);

// Balancea oferta y demanda agregando un origen o destino ficticio de costo 0 si es necesario.
Instancia balancear(const Instancia& orig);

// Métodos constructivos para obtener una solución básica factible inicial.
Resultado resolverEsquinaNoroeste(const Instancia& bal);
Resultado resolverCostoMinimo(const Instancia& bal);
Resultado resolverVogel(const Instancia& bal);
Resultado resolverHeuristicaPromedio(const Instancia& bal, std::ostream* traza = nullptr);
Resultado resolverHeuristicaOportunidad(const Instancia& bal, std::ostream* traza = nullptr);
Resultado resolverHeuristicaReducida(const Instancia& bal, std::ostream* traza = nullptr);

// Refinamiento exacto al óptimo global mediante el método MODI (u-v / multiplicadores).
Resultado optimizarMODI(const Instancia& bal, const Resultado& inicial);

// Valida asignaciones no negativas, cuadre exacto de ofertas/demandas y costo total.
bool validarFactibilidad(const Instancia& bal, const Resultado& res);

// Ejecuta los 6 métodos constructivos + Óptimo Global (MODI), ordenados por costo ascendente.
std::vector<Resultado> compararMetodos(const Instancia& inst, std::ostream* trazaV3 = nullptr);

// Genera una instancia balanceada aleatoria reproducible.
Instancia generarInstanciaAleatoria(
    int filas,
    int cols,
    std::mt19937& rng,
    int costoMin = 1,
    int costoMax = 100
);

// Ejecuta benchmark estadístico sobre numInstancias aleatorias de tamaño filas x cols.
std::vector<ResumenMetodoBenchmark> ejecutarBenchmark(
    int numInstancias,
    int filas,
    int cols,
    unsigned int seed = 42
);

// Utilidades de impresión.
void imprimirMatrizCostos(std::ostream& out, const Instancia& inst);
void imprimirAsignacion(std::ostream& out, const Resultado& res);
void imprimirTablaComparativa(
    std::ostream& out,
    const Instancia& bal,
    const std::vector<Resultado>& resultados
);
void imprimirTablaBenchmark(
    std::ostream& out,
    int numInstancias,
    int filas,
    int cols,
    unsigned int seed,
    const std::vector<ResumenMetodoBenchmark>& resumen
);

}  // namespace transporte

#endif  // TRANSPORTE_HPP
