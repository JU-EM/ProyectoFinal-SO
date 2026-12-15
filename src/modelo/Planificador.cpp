#include "Planificador.h"
#include <tuple>

void Planificador::configurar(PoliticaCPU pol, int quantum) {
    pol_ = pol;
    quantum_ = quantum < 1 ? 1 : quantum;
    reiniciar();
}

void Planificador::reiniciar() {
    listos_.clear();
    actual_ = -1;
    usadoQuantum_ = 0;
}

void Planificador::agregarListo(int idx) {
    listos_.push_back(idx);
}

// Clave de comparación de cada política. Empates: menor llegada, luego menor pid.
int Planificador::extraerMejor(const std::vector<Proceso>& ps) {
    if (listos_.empty()) {
        return -1;
    }

    auto clave = [&](int idx) {
        const Proceso& p = ps[idx];
        int k = 0;
        switch (pol_) {
        case PoliticaCPU::FCFS:
            k = p.llegada;
            break;  // argmin a_j
        case PoliticaCPU::SJF:
            k = p.rafaga;
            break;  // argmin r_j
        case PoliticaCPU::SRTF:
            k = p.restante;
            break;  // argmin rho_j(t)
        case PoliticaCPU::Prioridad:
            k = p.prioridad;
            break;  // argmin pi_j
        case PoliticaCPU::RoundRobin:
            k = 0;
            break;  // orden de la cola
        }
        return std::make_tuple(k, p.llegada, p.pid);
    };

    int mejorPos = 0;
    if (pol_ != PoliticaCPU::RoundRobin) {
        for (int pos = 1; pos < (int)listos_.size(); ++pos) {
            if (clave(listos_[pos]) < clave(listos_[mejorPos])) {
                mejorPos = pos;
            }
        }
    }
    int idx = listos_[mejorPos];
    listos_.erase(listos_.begin() + mejorPos);
    return idx;
}

int Planificador::elegir(std::vector<Proceso>& ps) {
    // SRTF es expulsivo: si alguien en R(t) tiene menos tiempo restante, expulsa al actual
    if (pol_ == PoliticaCPU::SRTF && actual_ != -1 && !listos_.empty()) {
        int candidato = extraerMejor(ps);
        if (ps[candidato].restante < ps[actual_].restante) {
            ps[actual_].estado = Estado::Listo;
            listos_.push_back(actual_);
            actual_ = candidato;
        } else {
            listos_.push_front(candidato);  // no gana: vuelve a la cola
        }
    }

    // CPU libre → tomar el mejor de la cola
    if (actual_ == -1) {
        actual_ = extraerMejor(ps);
        usadoQuantum_ = 0;
    }

    if (actual_ != -1) {
        ps[actual_].estado = Estado::Ejecutando;
    }
    return actual_;
}

int Planificador::despuesDeEjecutar(std::vector<Proceso>& ps, int t) {
    if (actual_ == -1) {
        return -1;
    }

    Proceso& p = ps[actual_];
    p.restante -= 1;  // rho_j ← rho_j - 1
    usadoQuantum_ += 1;

    if (p.restante == 0) {  // terminó al final de la unidad t
        p.estado = Estado::Terminado;
        p.tFin = t + 1;  // f_j
        int fin = actual_;
        actual_ = -1;
        return fin;
    }

    if (pol_ == PoliticaCPU::RoundRobin && usadoQuantum_ >= quantum_) {
        p.estado = Estado::Listo;  // agotó su quantum: al final de R(t)
        listos_.push_back(actual_);
        actual_ = -1;
    }
    return -1;
}
