#include "transporte.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {

void imprimirAyuda(const char* prog) {
    std::cout
        << "Uso: " << prog << " [opciones]\n\n"
        << "Opciones:\n"
        << "  --file <ruta>     Lee la instancia desde un archivo de texto.\n"
        << "  --verbose, -v     Muestra la traza paso a paso de Heuristica Reducida v3.\n"
        << "  --benchmark <N>   Ejecuta un benchmark sobre N instancias aleatorias.\n"
        << "  --size <MxN>      Dimension de matrices para --benchmark (defecto: 8x8).\n"
        << "  --seed <S>        Semilla reproducible para --benchmark (defecto: 42).\n"
        << "  --help, -h        Muestra esta ayuda.\n\n"
        << "Formato de entrada (archivo o interactivo):\n"
        << "  m n\n"
        << "  matriz de costos (m filas x n columnas, enteros >= 0)\n"
        << "  ofertas (m enteros >= 0)\n"
        << "  demandas (n enteros >= 0)\n";
}

bool parseSize(const std::string& text, int& filas, int& cols) {
    auto pos = text.find('x');
    if (pos == std::string::npos) pos = text.find('X');
    if (pos == std::string::npos || pos == 0 || pos + 1 >= text.size()) return false;
    try {
        filas = std::stoi(text.substr(0, pos));
        cols = std::stoi(text.substr(pos + 1));
    } catch (...) {
        return false;
    }
    return filas > 0 && cols > 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string filePath;
    bool verbose = false;
    int numBenchmark = 0;
    int benchFilas = 8;
    int benchCols = 8;
    unsigned int seed = 42;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            imprimirAyuda(argv[0]);
            return 0;
        } else if (arg == "--verbose" || arg == "-v") {
            verbose = true;
        } else if (arg == "--file") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --file requiere una ruta de archivo.\n";
                return 1;
            }
            filePath = argv[++i];
        } else if (arg == "--benchmark") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --benchmark requiere un numero entero positivo.\n";
                return 1;
            }
            try {
                numBenchmark = std::stoi(argv[++i]);
            } catch (...) {
                numBenchmark = 0;
            }
            if (numBenchmark <= 0) {
                std::cerr << "Error: --benchmark debe ser un entero positivo.\n";
                return 1;
            }
        } else if (arg == "--size") {
            if (i + 1 >= argc || !parseSize(argv[++i], benchFilas, benchCols)) {
                std::cerr << "Error: --size debe tener formato MxN con enteros positivos (ej. 8x8).\n";
                return 1;
            }
        } else if (arg == "--seed") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --seed requiere un entero.\n";
                return 1;
            }
            try {
                seed = static_cast<unsigned int>(std::stoul(argv[++i]));
            } catch (...) {
                std::cerr << "Error: semilla invalida.\n";
                return 1;
            }
        } else {
            std::cerr << "Error: opcion desconocida '" << arg << "'. Usa --help para ver las opciones.\n";
            return 1;
        }
    }

    if (numBenchmark > 0) {
        auto resumen = transporte::ejecutarBenchmark(numBenchmark, benchFilas, benchCols, seed);
        transporte::imprimirTablaBenchmark(std::cout, numBenchmark, benchFilas, benchCols, seed, resumen);
        return 0;
    }

    transporte::Instancia inst;
    std::string error;

    if (!filePath.empty()) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "Error: no se pudo abrir el archivo '" << filePath << "'.\n";
            return 1;
        }
        if (!transporte::leerInstancia(file, inst, error, false)) {
            std::cerr << "Error al leer instancia: " << error << "\n";
            return 1;
        }
    } else {
        if (!transporte::leerInstancia(std::cin, inst, error, true)) {
            std::cerr << "\nError: " << error << "\n";
            return 1;
        }
    }

    transporte::Instancia bal = transporte::balancear(inst);
    std::cout << "\n";
    transporte::imprimirMatrizCostos(std::cout, bal);

    if (verbose) {
        std::cout << "\n--- Traza paso a paso: Heuristica Reducida v3 ---\n";
    }

    auto resultados = transporte::compararMetodos(inst, verbose ? &std::cout : nullptr);

    const transporte::Resultado* resV3 = nullptr;
    const transporte::Resultado* resModi = nullptr;
    for (const auto& r : resultados) {
        if (r.metodo == "Heuristica Reducida v3") resV3 = &r;
        if (r.metodo == "Optimo Global (MODI)") resModi = &r;
    }

    if (resV3) {
        transporte::imprimirAsignacion(std::cout, *resV3);
    }
    if (resModi && resV3 && resModi->costoTotal != resV3->costoTotal) {
        transporte::imprimirAsignacion(std::cout, *resModi);
    }

    transporte::imprimirTablaComparativa(std::cout, bal, resultados);
    return 0;
}
