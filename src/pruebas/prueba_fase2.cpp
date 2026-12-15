#include <iostream>
#include <vector>
#include "../modelo/Politicas.h"

int main() {
    // Ejercicio 1: huecos 80 | 35 | 60 | 150  (pid = -1 → libres)
    // Los índices en C++ empiezan en 0, por eso sumamos 1 al imprimir
    std::vector<Bloque> mem = {
        {0, 80, -1, 0},
        {80, 35, -1, 0},
        {115, 60, -1, 0},
        {175, 150, -1, 0},
    };

    int m = 55;
    std::cout << "Proceso m = " << m << "\n";
    std::cout << "  Primer Ajuste: i* = " << elegirHueco(mem, m, Politica::PrimerAjuste) + 1 << "\n";
    std::cout << "  Mejor Ajuste:  i* = " << elegirHueco(mem, m, Politica::MejorAjuste) + 1 << "\n";
    std::cout << "  Peor Ajuste:   i* = " << elegirHueco(mem, m, Politica::PeorAjuste) + 1 << "\n";

    // Siguiente Ajuste: la última asignación quedó en el hueco 3 (índice 2 en C++)
    int u = 2;
    std::cout << "  Siguiente Ajuste (u = 3): i* = " << elegirHueco(mem, m, Politica::SiguienteAjuste, u) + 1
              << "\n";

    // Ejercicio 2: m = 200, ningún hueco alcanza
    int r = elegirHueco(mem, 200, Politica::PrimerAjuste);
    std::cout << "Proceso m = 200 → " << (r == -1 ? "C_j vacio, espera" : "asignado") << "\n";
}
