#pragma once
#include <vector>
#include "Bloque.h"
#include "Politicas.h"

enum class TipoParticion { Fija, Dinamica };

// Gestor de memoria: guarda la lista de bloques ordenada por dirección
// y aplica las operaciones del formulario (asignar, dividir, liberar, fusionar).
class Memoria {
public:
    void configurarFija(const std::vector<int>& particiones);  // s_1, s_2, ..., s_n
    void configurarDinamica(int S);                            // un solo hueco de tamaño S

    // Intenta colocar al proceso. Devuelve el índice i* usado, o -1 si C_j = ∅
    int asignar(int pid, int m, Politica pol);
    void liberar(int pid);

    // ¿Podría entrar alguna vez (con la memoria vacía)?
    bool cabeAlgunaVez(int m) const;

    // Siguiente Ajuste: dirección donde continúa la próxima búsqueda
    int puntero() const { return puntero_; }

    const std::vector<Bloque>& bloques() const { return mem_; }
    TipoParticion tipo() const { return tipo_; }
    int total() const { return S_; }

    // --- Indicadores (sección 6 del formulario) ---
    int usado() const;           // U  = Σ m_j
    int fragInterna() const;     // FI = Σ (s_i - m_j(i))
    int libre() const;           // L  = Σ h_i
    int mayorHueco() const;      // max h_i
    int cantidadHuecos() const;  // k

private:
    void fusionarHuecos();           // solo en dinámicas
    int indiceDesdePuntero() const;  // u: primer bloque que contiene o sigue al puntero

    std::vector<Bloque> mem_;
    TipoParticion tipo_ = TipoParticion::Dinamica;
    int S_ = 0;
    int puntero_ = 0;  // dirección (KB) donde quedó la última asignación
};
