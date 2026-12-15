#include "Memoria.h"
#include <algorithm>

void Memoria::configurarFija(const std::vector<int>& particiones) {
    tipo_ = TipoParticion::Fija;
    mem_.clear();
    int inicio = 0;
    for (int s : particiones) {
        mem_.push_back({inicio, s, -1, 0});
        inicio += s;
    }
    S_ = inicio;  // S = Σ s_i
    puntero_ = 0;
}

void Memoria::configurarDinamica(int S) {
    tipo_ = TipoParticion::Dinamica;
    S_ = S;
    mem_ = {{0, S, -1, 0}};  // al inicio: k = 1, h_1 = S
    puntero_ = 0;
}

int Memoria::indiceDesdePuntero() const {
    for (int i = 0; i < (int)mem_.size(); ++i) {
        if (mem_[i].fin() > puntero_) {
            return i;
        }
    }
    return 0;  // el puntero quedó al final: se da la vuelta
}

int Memoria::asignar(int pid, int m, Politica pol) {
    int i = elegirHueco(mem_, m, pol, indiceDesdePuntero());
    if (i == -1) {
        return -1;  // C_j = ∅ → el proceso espera
    }

    if (tipo_ == TipoParticion::Fija) {
        // La partición completa pasa a ser del proceso (s_i no cambia)
        mem_[i].pid = pid;
        mem_[i].tamUsado = m;
    } else {
        // División: [d, d+h) → [d, d+m) ∪ [d+m, d+h)
        int sobrante = mem_[i].tamanio - m;
        mem_[i].pid = pid;
        mem_[i].tamanio = m;
        mem_[i].tamUsado = m;
        if (sobrante > 0) {
            Bloque hueco{mem_[i].inicio + m, sobrante, -1, 0};
            mem_.insert(mem_.begin() + i + 1, hueco);
        }
    }

    // Siguiente Ajuste continúa justo después de lo que se acaba de asignar
    puntero_ = mem_[i].fin();
    if (puntero_ >= S_) {
        puntero_ = 0;
    }
    return i;
}

void Memoria::liberar(int pid) {
    for (Bloque& b : mem_) {
        if (b.pid == pid) {
            b.pid = -1;
            b.tamUsado = 0;
        }
    }
    if (tipo_ == TipoParticion::Dinamica) {
        fusionarHuecos();
    }
}

void Memoria::fusionarHuecos() {
    // Fusión: si d_a + h_a = d_b y ambos libres → [d_a, d_a + h_a + h_b)
    for (int i = 0; i + 1 < (int)mem_.size();) {
        Bloque& a = mem_[i];
        const Bloque& b = mem_[i + 1];
        if (a.estaLibre() && b.estaLibre() && a.fin() == b.inicio) {
            a.tamanio += b.tamanio;
            mem_.erase(mem_.begin() + i + 1);  // no avanzamos: puede haber otro libre seguido
        } else {
            ++i;
        }
    }
}

bool Memoria::cabeAlgunaVez(int m) const {
    if (tipo_ == TipoParticion::Dinamica) {
        return m <= S_;
    }
    for (const Bloque& b : mem_) {
        if (b.tamanio >= m) {
            return true;  // alguna partición fija alcanza
        }
    }
    return false;
}

int Memoria::usado() const {
    int U = 0;
    for (const Bloque& b : mem_) {
        if (!b.estaLibre()) {
            U += b.tamUsado;
        }
    }
    return U;
}

int Memoria::fragInterna() const {
    int FI = 0;
    for (const Bloque& b : mem_) {
        FI += b.fragInterna();
    }
    return FI;
}

int Memoria::libre() const {
    int L = 0;
    for (const Bloque& b : mem_) {
        if (b.estaLibre()) {
            L += b.tamanio;
        }
    }
    return L;
}

int Memoria::mayorHueco() const {
    int mx = 0;
    for (const Bloque& b : mem_) {
        if (b.estaLibre()) {
            mx = std::max(mx, b.tamanio);
        }
    }
    return mx;
}

int Memoria::cantidadHuecos() const {
    int k = 0;
    for (const Bloque& b : mem_) {
        if (b.estaLibre()) {
            ++k;
        }
    }
    return k;
}
