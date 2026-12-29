#include "transporte.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>

namespace {

int g_failed = 0;
int g_passed = 0;

void check(bool cond, const std::string& label) {
    if (cond) {
        std::cout << "[PASS] " << label << "\n";
        ++g_passed;
    } else {
        std::cerr << "[FAIL] " << label << "\n";
        ++g_failed;
    }
}

void verificarInvarianciaMODI(const transporte::Instancia& inst, const std::string& label) {
    auto bal = transporte::balancear(inst);
    auto en = transporte::resolverEsquinaNoroeste(bal);
    auto cm = transporte::resolverCostoMinimo(bal);
    auto vam = transporte::resolverVogel(bal);
    auto v1 = transporte::resolverHeuristicaPromedio(bal);
    auto v2 = transporte::resolverHeuristicaOportunidad(bal);
    auto v3 = transporte::resolverHeuristicaReducida(bal);

    auto optEN = transporte::optimizarMODI(bal, en);
    auto optVAM = transporte::optimizarMODI(bal, vam);
    auto optV2 = transporte::optimizarMODI(bal, v2);
    auto optV3 = transporte::optimizarMODI(bal, v3);

    bool factibles =
        transporte::validarFactibilidad(bal, en) &&
        transporte::validarFactibilidad(bal, cm) &&
        transporte::validarFactibilidad(bal, vam) &&
        transporte::validarFactibilidad(bal, v1) &&
        transporte::validarFactibilidad(bal, v2) &&
        transporte::validarFactibilidad(bal, v3) &&
        transporte::validarFactibilidad(bal, optEN) &&
        transporte::validarFactibilidad(bal, optVAM) &&
        transporte::validarFactibilidad(bal, optV2) &&
        transporte::validarFactibilidad(bal, optV3);

    bool mismoOptimo =
        (optEN.costoTotal == optVAM.costoTotal) &&
        (optVAM.costoTotal == optV2.costoTotal) &&
        (optV2.costoTotal == optV3.costoTotal);

    bool mejoraATodos =
        optV3.costoTotal <= en.costoTotal &&
        optV3.costoTotal <= cm.costoTotal &&
        optV3.costoTotal <= vam.costoTotal &&
        optV3.costoTotal <= v1.costoTotal &&
        optV3.costoTotal <= v2.costoTotal &&
        optV3.costoTotal <= v3.costoTotal;

    check(factibles && mismoOptimo && mejoraATodos, "invariancia MODI: " + label);
}

void testCaso3x3Balanceado() {
    transporte::Instancia inst;
    inst.filas = 3;
    inst.cols = 3;
    inst.costos = {
        {4, 8, 8},
        {16, 24, 16},
        {8, 16, 24},
    };
    inst.oferta = {76, 82, 77};
    inst.demanda = {72, 102, 61};

    auto bal = transporte::balancear(inst);
    check(!bal.fueBalanceado, "3x3 ya esta balanceado");

    auto resultados = transporte::compararMetodos(inst);
    check(resultados.size() == 7, "3x3 devuelve 6 constructivos + MODI");

    long long costoEN = -1;
    long long costoVAM = -1;
    long long costoV1 = -1;
    long long costoV2 = -1;
    long long costoOpt = -1;

    for (const auto& r : resultados) {
        check(transporte::validarFactibilidad(bal, r), "3x3 factible: " + r.metodo);
        if (r.metodo == "Esquina Noroeste") costoEN = r.costoTotal;
        if (r.metodo == "Aproximacion de Vogel (VAM)") costoVAM = r.costoTotal;
        if (r.metodo == "Heuristica Promedio v1") costoV1 = r.costoTotal;
        if (r.metodo == "Heuristica Oportunidad v2") costoV2 = r.costoTotal;
        if (r.metodo == "Optimo Global (MODI)") costoOpt = r.costoTotal;
    }

    check(costoV1 == 3152, "3x3 Heuristica Promedio v1 mantiene 3152");
    check(costoV2 == 2744, "3x3 Heuristica Oportunidad v2 alcanza optimo 2744");
    check(costoOpt == 2744, "3x3 MODI confirma optimo global 2744");
    check(costoV2 < costoV1, "3x3 v2 supera estrictamente a v1");
    check(costoVAM <= costoEN, "3x3 Vogel <= Esquina Noroeste");
    verificarInvarianciaMODI(inst, "3x3 balanceado");
}

void testDesbalanceadoExcesoOferta() {
    transporte::Instancia inst;
    inst.filas = 3;
    inst.cols = 3;
    inst.costos = {
        {4, 8, 8},
        {16, 24, 16},
        {8, 16, 24},
    };
    inst.oferta = {100, 80, 70};   // 250
    inst.demanda = {60, 90, 50};   // 200

    auto bal = transporte::balancear(inst);
    check(bal.fueBalanceado && bal.tieneDestinoFicticio && bal.cols == 4,
          "exceso oferta agrega destino ficticio");
    verificarInvarianciaMODI(inst, "exceso oferta 3x3");
}

void testDesbalanceadoExcesoDemanda() {
    transporte::Instancia inst;
    inst.filas = 2;
    inst.cols = 3;
    inst.costos = {
        {5, 9, 4},
        {7, 3, 6},
    };
    inst.oferta = {40, 50};       // 90
    inst.demanda = {30, 40, 50};  // 120

    auto bal = transporte::balancear(inst);
    check(bal.fueBalanceado && bal.tieneOrigenFicticio && bal.filas == 3,
          "exceso demanda agrega origen ficticio");
    verificarInvarianciaMODI(inst, "exceso demanda 2x3");
}

void testCasosBordeYDegenerados() {
    transporte::Instancia deg;
    deg.filas = 2;
    deg.cols = 2;
    deg.costos = {
        {3, 7},
        {5, 2},
    };
    deg.oferta = {10, 10};
    deg.demanda = {10, 10};
    verificarInvarianciaMODI(deg, "degenerado 2x2");

    transporte::Instancia uno;
    uno.filas = 1;
    uno.cols = 1;
    uno.costos = {{15}};
    uno.oferta = {42};
    uno.demanda = {42};
    auto rUno = transporte::optimizarMODI(uno, transporte::resolverHeuristicaOportunidad(uno));
    check(transporte::validarFactibilidad(uno, rUno) && rUno.costoTotal == 630, "1x1 exacto 630");

    transporte::Instancia cuatro;
    cuatro.filas = 4;
    cuatro.cols = 4;
    cuatro.costos = {
        {12, 7, 10, 14},
        {8, 15, 9, 6},
        {11, 13, 5, 12},
        {9, 10, 16, 7},
    };
    cuatro.oferta = {50, 60, 45, 55};
    cuatro.demanda = {40, 65, 55, 50};
    verificarInvarianciaMODI(cuatro, "4x4 balanceado");
}

void testInvarianciaAleatoria() {
    std::mt19937 rng(2026);
    for (int k = 0; k < 15; ++k) {
        auto inst = transporte::generarInstanciaAleatoria(5, 5, rng);
        verificarInvarianciaMODI(inst, "aleatorio 5x5 #" + std::to_string(k + 1));
    }
    for (int k = 0; k < 10; ++k) {
        auto inst = transporte::generarInstanciaAleatoria(7, 7, rng);
        verificarInvarianciaMODI(inst, "aleatorio 7x7 #" + std::to_string(k + 1));
    }
}

void testBenchmark() {
    auto resumen = transporte::ejecutarBenchmark(15, 5, 5, 123);
    check(resumen.size() == 7, "benchmark devuelve 7 filas de resumen");
    bool okModi = false;
    for (const auto& s : resumen) {
        if (s.metodo == "Optimo Global (MODI)") {
            okModi = (std::fabs(s.gapPromedioPct) < 1e-9) && (std::fabs(s.pctOptimo - 100.0) < 1e-9);
        }
    }
    check(okModi, "benchmark MODI logra 0.00% gap y 100% optimo");
}

}  // namespace

int main() {
    testCaso3x3Balanceado();
    testDesbalanceadoExcesoOferta();
    testDesbalanceadoExcesoDemanda();
    testCasosBordeYDegenerados();
    testInvarianciaAleatoria();
    testBenchmark();

    std::cout << "\nResumen: " << g_passed << " pasaron, " << g_failed << " fallaron.\n";
    return g_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
