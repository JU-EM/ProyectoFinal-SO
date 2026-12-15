#pragma once
#include <string>
#include <vector>
#include "Memoria.h"
#include "Planificador.h"
#include "Proceso.h"

// Parámetros que elige el usuario
struct ConfigSimulacion {
    TipoParticion tipo = TipoParticion::Dinamica;
    int S = 1000;                  // tamaño de memoria (solo dinámicas)
    std::vector<int> particiones;  // s_i (solo fijas)
    Politica politicaMemoria = Politica::PrimerAjuste;
    PoliticaCPU politicaCPU = PoliticaCPU::FCFS;
    int quantum = 2;
};

enum class TipoEvento { Llegada, Asignacion, Espera, CPU, Fin, Rechazo };

struct Evento {
    int t = 0;
    TipoEvento tipo = TipoEvento::Llegada;
    std::string texto;
};

// Fotografía del sistema en el instante t (lo que se grafica)
struct Instantanea {
    int t = 0;
    std::vector<Bloque> bloques;
    std::vector<Estado> estados;   // estado de cada proceso
    std::vector<int> restantes;    // rho_j(t) de cada proceso
    int enCPU = -1;                // índice del proceso en CPU
    std::vector<int> colaMemoria;  // Q_mem(t)
    std::vector<int> colaListos;   // R(t)

    int S = 0, U = 0, FI = 0, L = 0, FE = 0;
    int mayorHueco = 0, huecos = 0;
    double IFE = 0.0;            // 1 - max h_i / L
    int punteroNF = -1;          // puntero de Siguiente Ajuste (-1 si no aplica)
    bool conservacionOK = true;  // S = U + FI + L

    // --- Uso de la CPU (como el Administrador de tareas) ---
    int cpuOcupado = 0;                 // unidades de CPU ocupadas en [0, t)
    double pctCPUAcumulado = 0.0;       // cpuOcupado / t · 100
    double pctCPU = 0.0;                // % de CPU en la ventana (t - V, t]
    std::vector<double> pctCPUProceso;  // % de CPU de cada proceso en la ventana

    double pct(int x) const { return S > 0 ? 100.0 * x / S : 0.0; }
};

// Ventana para el % de CPU "en vivo": últimos V instantes, incluido el actual
inline constexpr int VENTANA_CPU = 5;

// Resumen numérico de una corrida (para la comparación de políticas)
struct Resumen {
    double retornoMedio = 0, esperaMedia = 0, respuestaMedia = 0;
    double usadoMedio = 0, fiMedio = 0, feMedio = 0, feMaximo = 0;
    int instantesConFE = 0, tiempoTotal = 0, terminados = 0, rechazados = 0;
    int cpuOcupada = 0;  // Σ r_j de los terminados
    int cpuOciosa = 0;   // tiempoTotal - cpuOcupada
    double usoCPU = 0;   // cpuOcupada / tiempoTotal · 100
};

// Planificador de largo plazo (memoria) + corto plazo (CPU), instante por instante
class Simulador {
public:
    bool ejecutar(const ConfigSimulacion& cfg, const std::vector<Proceso>& entrada, std::string* error = nullptr);

    const std::vector<Instantanea>& instantes() const { return instantes_; }
    const std::vector<Proceso>& procesos() const { return procesos_; }
    const std::vector<Evento>& eventos() const { return eventos_; }
    const ConfigSimulacion& config() const { return cfg_; }
    Resumen resumen() const;

private:
    Instantanea fotografiar(int t, const std::vector<int>& colaMem) const;
    void registrar(int t, TipoEvento tipo, const std::string& texto);
    void calcularUsoCPU();

    ConfigSimulacion cfg_;
    Memoria memoria_;
    Planificador cpu_;
    std::vector<Proceso> procesos_;
    std::vector<Instantanea> instantes_;
    std::vector<Evento> eventos_;
};
