#pragma once
#include <string>

enum class Estado {
    NoLlegado,         // aún no llega (t < a_j)
    EsperandoMemoria,  // está en Q_mem: C_j = ∅
    Listo,             // cargado en memoria, en R(t)
    Ejecutando,        // tiene la CPU
    Terminado,         // rho_j = 0
    Rechazado          // m_j no cabe nunca (m_j > mayor partición o m_j > S)
};

struct Proceso {
    // --- Datos de entrada ---
    int pid = 0;
    std::string nombre;  // "P1", "P2", ...
    int tamanio = 0;     // m_j
    int llegada = 0;     // a_j
    int rafaga = 0;      // r_j
    int prioridad = 0;   // pi_j (menor = más prioritario)

    // --- Estado de simulación ---
    int restante = 0;  // rho_j(t)
    Estado estado = Estado::NoLlegado;
    int tCarga = -1;       // instante en que obtuvo memoria
    int tPrimeraCPU = -1;  // instante en que usó la CPU por primera vez
    int tFin = -1;         // f_j

    int retorno() const { return tFin - llegada; }           // T_j = f_j - a_j
    int espera() const { return retorno() - rafaga; }        // W_j = T_j - r_j
    int respuesta() const { return tPrimeraCPU - llegada; }  // R_j = primera CPU - a_j
};

// Nombre legible del estado (para tablas y bitácora)
inline std::string nombreEstado(Estado e) {
    switch (e) {
    case Estado::NoLlegado:
        return "No llegado";
    case Estado::EsperandoMemoria:
        return "Esperando memoria";
    case Estado::Listo:
        return "Listo";
    case Estado::Ejecutando:
        return "Ejecutando";
    case Estado::Terminado:
        return "Terminado";
    case Estado::Rechazado:
        return "Rechazado";
    }
    return "?";
}
