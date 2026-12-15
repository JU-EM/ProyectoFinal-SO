#pragma once
#include <deque>
#include <string>
#include <vector>
#include "Proceso.h"

// Políticas de planificación de CPU (sección 7 del formulario)
enum class PoliticaCPU { FCFS, SJF, SRTF, Prioridad, RoundRobin };

inline std::string nombrePoliticaCPU(PoliticaCPU p) {
    switch (p) {
    case PoliticaCPU::FCFS:
        return "FCFS";
    case PoliticaCPU::SJF:
        return "SJF";
    case PoliticaCPU::SRTF:
        return "SRTF";
    case PoliticaCPU::Prioridad:
        return "Prioridad";
    case PoliticaCPU::RoundRobin:
        return "Round Robin";
    }
    return "?";
}

// Planificador de corto plazo: decide quién usa la CPU entre los procesos
// que YA están cargados en memoria (cola de listos R(t)).
// Trabaja con índices sobre el vector de procesos del simulador.
class Planificador {
public:
    void configurar(PoliticaCPU pol, int quantum);
    void reiniciar();

    void agregarListo(int idx);                              // entra a R(t)
    int elegir(std::vector<Proceso>& ps);                    // j* ; -1 si la CPU queda ociosa
    int despuesDeEjecutar(std::vector<Proceso>& ps, int t);  // devuelve el idx que terminó, o -1

    const std::deque<int>& listos() const { return listos_; }
    int actual() const { return actual_; }

private:
    int extraerMejor(const std::vector<Proceso>& ps);  // argmin según la política

    PoliticaCPU pol_ = PoliticaCPU::FCFS;
    int quantum_ = 2;
    std::deque<int> listos_;
    int actual_ = -1;
    int usadoQuantum_ = 0;
};
