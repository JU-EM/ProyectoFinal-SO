#include "Simulador.h"
#include <algorithm>

static std::string rango(const Bloque& b) {
    return "[" + std::to_string(b.inicio) + ", " + std::to_string(b.fin()) + ")";
}

void Simulador::registrar(int t, TipoEvento tipo, const std::string& texto) {
    eventos_.push_back({t, tipo, texto});
}

bool Simulador::ejecutar(const ConfigSimulacion& cfg, const std::vector<Proceso>& entrada, std::string* error) {
    cfg_ = cfg;
    instantes_.clear();
    eventos_.clear();

    // --- Validación ---
    if (entrada.empty()) {
        if (error) {
            *error = "No hay procesos.";
        }
        return false;
    }
    if (cfg.tipo == TipoParticion::Fija) {
        if (cfg.particiones.empty()) {
            if (error) {
                *error = "Defina al menos una partición.";
            }
            return false;
        }
        for (int s : cfg.particiones) {
            if (s <= 0) {
                if (error) {
                    *error = "Las particiones deben ser positivas.";
                }
                return false;
            }
        }
        memoria_.configurarFija(cfg.particiones);
    } else {
        if (cfg.S <= 0) {
            if (error) {
                *error = "El tamaño de memoria debe ser positivo.";
            }
            return false;
        }
        memoria_.configurarDinamica(cfg.S);
    }

    // --- Reinicio del estado de cada proceso ---
    procesos_ = entrada;
    for (int i = 0; i < (int)procesos_.size(); ++i) {
        Proceso& p = procesos_[i];
        if (p.tamanio <= 0 || p.rafaga <= 0 || p.llegada < 0) {
            if (error) {
                *error = "El proceso " + p.nombre + " tiene datos inválidos.";
            }
            return false;
        }
        p.pid = i + 1;          // pid = índice + 1 (el bloque guarda el pid)
        p.restante = p.rafaga;  // rho_j(0) = r_j
        p.estado = Estado::NoLlegado;
        p.tCarga = p.tPrimeraCPU = p.tFin = -1;
    }

    cpu_.configurar(cfg.politicaCPU, cfg.quantum);
    std::vector<int> colaMem;  // Q_mem(t), en orden de llegada
    std::vector<bool> avisoEspera(procesos_.size(), false);
    int ultimoEnCPU = -1;

    auto todosFinalizados = [&] {
        return std::all_of(procesos_.begin(), procesos_.end(), [](const Proceso& p) {
            return p.estado == Estado::Terminado || p.estado == Estado::Rechazado;
        });
    };

    const int LIMITE = 100000;
    for (int t = 0; t <= LIMITE; ++t) {

        // 1) Llegadas: a_j = t → Q_mem
        for (int i = 0; i < (int)procesos_.size(); ++i) {
            Proceso& p = procesos_[i];
            if (p.llegada != t) {
                continue;
            }
            if (!memoria_.cabeAlgunaVez(p.tamanio)) {
                p.estado = Estado::Rechazado;
                registrar(t, TipoEvento::Rechazo,
                          p.nombre + " rechazado: m = " + std::to_string(p.tamanio) +
                              " no cabe nunca en la memoria");
            } else {
                p.estado = Estado::EsperandoMemoria;
                colaMem.push_back(i);
                registrar(t, TipoEvento::Llegada, p.nombre + " llega (m = " + std::to_string(p.tamanio) + ")");
            }
        }

        // 2) Asignación de memoria (planificador de largo plazo)
        for (auto it = colaMem.begin(); it != colaMem.end();) {
            Proceso& p = procesos_[*it];
            int i = memoria_.asignar(p.pid, p.tamanio, cfg.politicaMemoria);
            if (i != -1) {
                p.estado = Estado::Listo;
                p.tCarga = t;
                cpu_.agregarListo(*it);
                registrar(t, TipoEvento::Asignacion,
                          p.nombre + " → bloque " + rango(memoria_.bloques()[i]) + " (" +
                              nombrePolitica(cfg.politicaMemoria) + ")");
                it = colaMem.erase(it);
            } else {
                if (!avisoEspera[*it]) {
                    avisoEspera[*it] = true;
                    bool fe = memoria_.libre() >= p.tamanio;
                    registrar(
                        t, TipoEvento::Espera,
                        p.nombre + " espera memoria: " +
                            (fe ? "fragmentación externa (L ≥ m, pero C = ∅)" : "memoria insuficiente (L < m)"));
                }
                ++it;
            }
        }

        // 3) Planificación de CPU (corto plazo)
        int enCPU = cpu_.elegir(procesos_);
        if (enCPU != -1) {
            Proceso& p = procesos_[enCPU];
            if (p.tPrimeraCPU == -1) {
                p.tPrimeraCPU = t;
            }
            if (enCPU != ultimoEnCPU) {
                registrar(t, TipoEvento::CPU,
                          p.nombre + " toma la CPU (" + nombrePoliticaCPU(cfg.politicaCPU) + ")");
            }
        }
        ultimoEnCPU = enCPU;

        // 4) Instantánea del instante t (lo que se grafica)
        bool fin = todosFinalizados();
        instantes_.push_back(fotografiar(t, colaMem));
        if (fin) {
            calcularUsoCPU();
            return true;
        }

        // 5) Ejecutar una unidad de CPU; si alguien termina, libera su memoria
        int termino = cpu_.despuesDeEjecutar(procesos_, t);
        if (termino != -1) {
            Proceso& p = procesos_[termino];
            memoria_.liberar(p.pid);
            registrar(t + 1, TipoEvento::Fin, p.nombre + " termina y libera " + std::to_string(p.tamanio) + " KB");
            ultimoEnCPU = -1;
        }
    }
    if (error) {
        *error = "La simulación superó el límite de tiempo.";
    }
    return false;
}

Instantanea Simulador::fotografiar(int t, const std::vector<int>& colaMem) const {
    Instantanea s;
    s.t = t;
    s.bloques = memoria_.bloques();
    for (const Proceso& p : procesos_) {
        s.estados.push_back(p.estado);
        s.restantes.push_back(p.restante);
    }
    s.enCPU = cpu_.actual();
    s.colaMemoria = colaMem;
    s.colaListos.assign(cpu_.listos().begin(), cpu_.listos().end());

    s.S = memoria_.total();
    s.U = memoria_.usado();
    s.FI = memoria_.fragInterna();
    s.L = memoria_.libre();
    s.mayorHueco = memoria_.mayorHueco();
    s.huecos = memoria_.cantidadHuecos();
    s.IFE = s.L > 0 ? 1.0 - double(s.mayorHueco) / s.L : 0.0;
    s.conservacionOK = (s.U + s.FI + s.L == s.S);
    if (cfg_.politicaMemoria == Politica::SiguienteAjuste) {
        s.punteroNF = memoria_.puntero();
    }

    // FE(t) = L si ∃ p_j en Q_mem con C_j = ∅ y L ≥ m_j
    for (int idx : colaMem) {
        if (s.L >= procesos_[idx].tamanio) {
            s.FE = s.L;
            break;
        }
    }
    return s;
}

// Uso de CPU a partir de quién estuvo en la CPU en cada instante.
// La instantánea t indica el proceso que ejecuta durante [t, t+1).
void Simulador::calcularUsoCPU() {
    const int n = (int)instantes_.size();
    const int numProcesos = (int)procesos_.size();
    int ocupado = 0;

    for (int t = 0; t < n; ++t) {
        Instantanea& s = instantes_[t];

        // Acumulado: unidades ya ejecutadas en [0, t)
        s.cpuOcupado = ocupado;
        if (t > 0) {
            s.pctCPUAcumulado = 100.0 * ocupado / t;
        } else {
            s.pctCPUAcumulado = 0.0;
        }

        // Ventana deslizante: instantes (t - V, t], incluido el actual
        int desde = std::max(0, t - VENTANA_CPU + 1);
        int v = t - desde + 1;
        int ocupadoVentana = 0;
        s.pctCPUProceso.assign(numProcesos, 0.0);
        for (int k = desde; k <= t; ++k) {
            int idx = instantes_[k].enCPU;
            if (idx >= 0) {
                s.pctCPUProceso[idx] += 1.0;
                ++ocupadoVentana;
            }
        }
        for (double& x : s.pctCPUProceso) {
            x = 100.0 * x / v;
        }
        s.pctCPU = 100.0 * ocupadoVentana / v;

        if (s.enCPU >= 0) {
            ++ocupado;
        }
    }
}

Resumen Simulador::resumen() const {
    Resumen r;
    if (instantes_.empty()) {
        return r;
    }
    for (const Instantanea& s : instantes_) {
        r.usadoMedio += s.pct(s.U);
        r.fiMedio += s.pct(s.FI);
        r.feMedio += s.pct(s.FE);
        r.feMaximo = std::max(r.feMaximo, s.pct(s.FE));
        if (s.FE > 0) {
            ++r.instantesConFE;
        }
    }
    int n = (int)instantes_.size();
    r.usadoMedio /= n;
    r.fiMedio /= n;
    r.feMedio /= n;
    r.tiempoTotal = instantes_.back().t;

    for (const Proceso& p : procesos_) {
        if (p.estado == Estado::Terminado) {
            r.retornoMedio += p.retorno();
            r.esperaMedia += p.espera();
            r.respuestaMedia += p.respuesta();
            ++r.terminados;
        } else if (p.estado == Estado::Rechazado) {
            ++r.rechazados;
        }
    }
    r.cpuOcupada = instantes_.back().cpuOcupado;
    r.cpuOciosa = r.tiempoTotal - r.cpuOcupada;
    if (r.tiempoTotal > 0) {
        r.usoCPU = 100.0 * r.cpuOcupada / r.tiempoTotal;
    }
    if (r.terminados > 0) {
        r.retornoMedio /= r.terminados;
        r.esperaMedia /= r.terminados;
        r.respuestaMedia /= r.terminados;
    }
    return r;
}
