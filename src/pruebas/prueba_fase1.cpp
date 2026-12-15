#include <iostream>
#include <vector>
#include "../modelo/Bloque.h"

// U = suma de m_j de los bloques ocupados
int calcularUsado(const std::vector<Bloque>& mem) {
    int U = 0;
    for (const Bloque& b : mem) {
        if (!b.estaLibre()) {
            U += b.tamUsado;
        }
    }
    return U;
}

// FI = suma de (s_i - m_j(i)) de los bloques ocupados
int calcularFI(const std::vector<Bloque>& mem) {
    int FI = 0;
    for (const Bloque& b : mem) {
        FI += b.fragInterna();
    }
    return FI;
}

// L = suma de s_i de los bloques libres
int calcularLibre(const std::vector<Bloque>& mem) {
    int L = 0;
    for (const Bloque& b : mem) {
        if (b.estaLibre()) {
            L += b.tamanio;
        }
    }
    return L;
}

int main() {
    // Ejercicio 3: particiones fijas 100 | 100 | 200
    std::vector<Bloque> mem = {
        {0, 100, 1, 70},     // P1
        {100, 100, 3, 90},   // P3
        {200, 200, 2, 120},  // P2
    };
    const int S = 400;

    int U = calcularUsado(mem), FI = calcularFI(mem), L = calcularLibre(mem);
    std::cout << "U=" << U << "  FI=" << FI << "  L=" << L << "\n";
    std::cout << "Conservacion: " << (U + FI + L == S ? "OK" : "ERROR") << "\n";
}
