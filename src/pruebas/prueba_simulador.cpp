// Prueba en consola del simulador completo (sin Qt)
#include <cstdio>
#include <vector>
#include "../modelo/Simulador.h"

static void correr(const char* titulo, const ConfigSimulacion& cfg, const std::vector<Proceso>& ps) {
    Simulador sim;
    std::string error;
    if (!sim.ejecutar(cfg, ps, &error)) {
        std::printf("ERROR: %s\n", error.c_str());
        return;
    }

    std::printf("\n===== %s =====\n", titulo);
    std::printf(" t |   U   FI    L   FE |  %%U    %%FI   %%L   %%FE |  IFE | k | ok | memoria\n");
    for (const Instantanea& s : sim.instantes()) {
        std::printf("%2d | %4d %4d %4d %4d | %5.1f %5.1f %5.1f %5.1f | %.2f | %d | %s | ", s.t, s.U, s.FI, s.L,
                    s.FE, s.pct(s.U), s.pct(s.FI), s.pct(s.L), s.pct(s.FE), s.IFE, s.huecos,
                    s.conservacionOK ? "OK" : "XX");
        for (const Bloque& b : s.bloques) {
            b.estaLibre() ? std::printf("[--%d] ", b.tamanio)
                          : std::printf("[P%d:%d/%d] ", b.pid, b.tamUsado, b.tamanio);
        }
        std::printf("\n");
    }
    for (const Proceso& p : sim.procesos()) {
        std::printf("%s  carga=%d fin=%d  T=%d W=%d  %s\n", p.nombre.c_str(), p.tCarga, p.tFin, p.retorno(),
                    p.espera(), nombreEstado(p.estado).c_str());
    }
    Resumen r = sim.resumen();
    std::printf("T medio=%.2f  W medio=%.2f  %%U medio=%.1f  %%FI medio=%.1f  %%FE medio=%.1f  t con FE=%d\n",
                r.retornoMedio, r.esperaMedia, r.usadoMedio, r.fiMedio, r.feMedio, r.instantesConFE);
}

int main() {
    // nombre, m_j, a_j, r_j, pi_j
    std::vector<Proceso> ps;
    auto agregar = [&](const char* n, int m, int a, int r, int pr) {
        Proceso p;
        p.nombre = n;
        p.tamanio = m;
        p.llegada = a;
        p.rafaga = r;
        p.prioridad = pr;
        ps.push_back(p);
    };
    agregar("P1", 200, 0, 2, 2);
    agregar("P2", 300, 1, 2, 2);
    agregar("P3", 200, 3, 2, 5);
    agregar("P4", 350, 3, 3, 5);
    agregar("P5", 400, 3, 2, 4);
    agregar("P6", 150, 5, 4, 5);
    agregar("P7", 50, 6, 4, 5);

    ConfigSimulacion din;
    din.tipo = TipoParticion::Dinamica;
    din.S = 1000;
    din.politicaCPU = PoliticaCPU::RoundRobin;
    din.quantum = 2;
    for (Politica pol :
         {Politica::PrimerAjuste, Politica::MejorAjuste, Politica::PeorAjuste, Politica::SiguienteAjuste}) {
        din.politicaMemoria = pol;
        correr(("Dinamica - " + nombrePolitica(pol)).c_str(), din, ps);
    }

    ConfigSimulacion fija = din;
    fija.tipo = TipoParticion::Fija;
    fija.particiones = {100, 200, 300, 400};
    fija.politicaMemoria = Politica::MejorAjuste;
    correr("Fija - Mejor Ajuste", fija, ps);
}
