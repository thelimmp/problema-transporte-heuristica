#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>

using namespace std;

class ProblemaTransporte {
private:
    int m = 0;
    int n = 0;
    vector<vector<int>> costos;
    vector<vector<int>> asignacion;
    vector<int> oferta;
    vector<int> demanda;
    vector<bool> filaActiva;
    vector<bool> columnaActiva;

    double calcularPenalizacionFila(int i) const {
        int minCosto = numeric_limits<int>::max();
        int maxCosto = numeric_limits<int>::min();
        for (int j = 0; j < n; j++) {
            if (columnaActiva[j]) {
                minCosto = min(minCosto, costos[i][j]);
                maxCosto = max(maxCosto, costos[i][j]);
            }
        }
        return (minCosto + maxCosto) / 2.0;
    }

    double calcularPenalizacionColumna(int j) const {
        int minCosto = numeric_limits<int>::max();
        int maxCosto = numeric_limits<int>::min();
        for (int i = 0; i < m; i++) {
            if (filaActiva[i]) {
                minCosto = min(minCosto, costos[i][j]);
                maxCosto = max(maxCosto, costos[i][j]);
            }
        }
        return (minCosto + maxCosto) / 2.0;
    }

    bool hayActivas() const {
        bool fila = any_of(filaActiva.begin(), filaActiva.end(), [](bool v) { return v; });
        bool col = any_of(columnaActiva.begin(), columnaActiva.end(), [](bool v) { return v; });
        return fila && col;
    }

public:
    bool leerDatos() {
        while (true) {
            cout << "Ingrese numero de origenes (filas): ";
            if (!(cin >> m) || m <= 0) {
                cerr << "Error: el numero de origenes debe ser un entero positivo.\n";
                return false;
            }

            cout << "Ingrese numero de destinos (columnas): ";
            if (!(cin >> n) || n <= 0) {
                cerr << "Error: el numero de destinos debe ser un entero positivo.\n";
                return false;
            }

            costos.assign(m, vector<int>(n, 0));
            asignacion.assign(m, vector<int>(n, 0));
            oferta.assign(m, 0);
            demanda.assign(n, 0);
            filaActiva.assign(m, true);
            columnaActiva.assign(n, true);

            cout << "Ingrese la matriz de costos (" << m << "x" << n << "):\n";
            for (int i = 0; i < m; i++) {
                for (int j = 0; j < n; j++) {
                    if (!(cin >> costos[i][j])) {
                        cerr << "Error: lectura invalida en la matriz de costos.\n";
                        return false;
                    }
                }
            }

            cout << "Ingrese las ofertas:\n";
            for (int i = 0; i < m; i++) {
                if (!(cin >> oferta[i]) || oferta[i] < 0) {
                    cerr << "Error: oferta invalida.\n";
                    return false;
                }
                if (oferta[i] == 0) {
                    filaActiva[i] = false;
                }
            }

            cout << "Ingrese las demandas:\n";
            for (int j = 0; j < n; j++) {
                if (!(cin >> demanda[j]) || demanda[j] < 0) {
                    cerr << "Error: demanda invalida.\n";
                    return false;
                }
                if (demanda[j] == 0) {
                    columnaActiva[j] = false;
                }
            }

            cout << "\nMatriz de costos:\n";
            for (int i = 0; i < m; i++) {
                for (int j = 0; j < n; j++) {
                    cout << costos[i][j] << "\t";
                }
                cout << "\n";
            }

            long long totalOferta = 0;
            long long totalDemanda = 0;
            for (int o : oferta) totalOferta += o;
            for (int d : demanda) totalDemanda += d;

            if (totalOferta == totalDemanda) {
                return true;
            }

            cout << "\nEl problema no esta balanceado:\n";
            cout << "   Total oferta: " << totalOferta << "\n";
            cout << "   Total demanda: " << totalDemanda << "\n";
            cout << "Por favor, ingrese datos balanceados.\n\n";
        }
    }

    void resolver() {
        cout << fixed << setprecision(2);

        while (hayActivas()) {
            double maxPen = -numeric_limits<double>::infinity();
            bool esFila = true;
            int idxSel = -1;

            for (int i = 0; i < m; i++) {
                if (filaActiva[i]) {
                    double pen = calcularPenalizacionFila(i);
                    cout << "Penalizacion fila " << (i + 1) << ": " << pen << "\n";
                    if (pen > maxPen) {
                        maxPen = pen;
                        esFila = true;
                        idxSel = i;
                    }
                }
            }

            for (int j = 0; j < n; j++) {
                if (columnaActiva[j]) {
                    double pen = calcularPenalizacionColumna(j);
                    cout << "Penalizacion columna " << (j + 1) << ": " << pen << "\n";
                    if (pen > maxPen) {
                        maxPen = pen;
                        esFila = false;
                        idxSel = j;
                    }
                }
            }

            if (idxSel == -1) break;

            if (esFila) {
                cout << "Penalizacion seleccionada: Fila " << (idxSel + 1)
                     << " con valor " << maxPen << "\n";
            } else {
                cout << "Penalizacion seleccionada: Columna " << (idxSel + 1)
                     << " con valor " << maxPen << "\n";
            }

            int filaSel = -1;
            int colSel = -1;
            int menor = numeric_limits<int>::max();

            if (esFila) {
                filaSel = idxSel;
                for (int j = 0; j < n; j++) {
                    if (columnaActiva[j] && costos[filaSel][j] < menor) {
                        menor = costos[filaSel][j];
                        colSel = j;
                    }
                }
            } else {
                colSel = idxSel;
                for (int i = 0; i < m; i++) {
                    if (filaActiva[i] && costos[i][colSel] < menor) {
                        menor = costos[i][colSel];
                        filaSel = i;
                    }
                }
            }

            if (filaSel == -1 || colSel == -1) break;

            int cantidad = min(oferta[filaSel], demanda[colSel]);
            asignacion[filaSel][colSel] = cantidad;

            cout << "Asignar " << cantidad << " a celda (" << (filaSel + 1)
                 << "," << (colSel + 1) << ") con costo "
                 << costos[filaSel][colSel] << "\n\n";

            cout << "Estado actual de la matriz de asignaciones:\n";
            for (int i = 0; i < m; i++) {
                for (int j = 0; j < n; j++) {
                    cout << asignacion[i][j] << "\t";
                }
                cout << "\n";
            }
            cout << "\n";

            oferta[filaSel] -= cantidad;
            demanda[colSel] -= cantidad;
            if (oferta[filaSel] == 0) filaActiva[filaSel] = false;
            if (demanda[colSel] == 0) columnaActiva[colSel] = false;
        }
    }

    void imprimirResultado() const {
        long long total = 0;
        long long unidades = 0;
        cout << "\nMatriz de asignaciones:\n";
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                cout << asignacion[i][j] << "\t";
                unidades += asignacion[i][j];
                total += static_cast<long long>(asignacion[i][j]) * costos[i][j];
            }
            cout << "\n";
        }
        cout << "\nTotal unidades asignadas: " << unidades << "\n";
        cout << "Costo total: " << total << "\n";
    }
};

int main() {
    ProblemaTransporte problema;
    if (!problema.leerDatos()) {
        return 1;
    }
    problema.resolver();
    problema.imprimirResultado();
    return 0;
}
