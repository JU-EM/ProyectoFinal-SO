#pragma once
#include <QMainWindow>
#include "../modelo/Simulador.h"

class QButtonGroup;
class QCheckBox;
class QVariantAnimation;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QScrollArea;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QTimer;
class BandaEncabezado;
class TarjetaKPI;
class WidgetMemoria;
class WidgetDona;
class WidgetEvolucion;
class WidgetEstados;
class WidgetGantt;
class WidgetRendimiento;
class TarjetaMetrica;
class WidgetBarras;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT
public:
    explicit VentanaPrincipal(QWidget* parent = nullptr);

    enum Pagina { PagConfig = 0, PagSimulacion = 1, PagAdministrador = 2, PagResultados = 3, PagTeoria = 4 };
    void irAPagina(int pagina);
    void mostrarInstante(int t);

private slots:
    void simular();
    void alternarReproduccion();
    void avanzarAutomatico();
    void aplicarProgreso(double p);
    void generarAleatorio();
    void exportarImagen();

private:
    // --- Construcción de la interfaz ---
    QWidget* crearBarraLateral();
    QWidget* crearBarraSuperior();
    QWidget* crearPaginaConfiguracion();
    QWidget* crearPaginaSimulacion();
    QWidget* crearPaginaResultados();
    QWidget* crearPaginaTeoria();
    QWidget* crearPaginaAdministrador();
    void actualizarAdministrador(int t);
    void seleccionarMetrica(int cual);
    QWidget* envolverEnScroll(QWidget* contenido);

    // --- Configuración ---
    void cargarEjemplo(bool fijo);
    void agregarFilaProceso(const QString& nombre, int m, int a, int r, int prioridad);
    void actualizarControlesConfig();
    bool leerEntrada(ConfigSimulacion& cfg, std::vector<Proceso>& ps, QString& error) const;

    // --- Resultados ---
    void actualizarResultados();
    void detenerReproduccion();
    void pintarKPIs(double p);
    int duracionAnimacion() const;

    // Navegación
    QStackedWidget* paginas_ = nullptr;
    QButtonGroup* grupoNav_ = nullptr;
    QFrame* barraLateral_ = nullptr;
    QLabel* insigniaProcesos_ = nullptr;

    // Página de configuración
    QComboBox* cbTipo_ = nullptr;
    QComboBox* cbPolMemoria_ = nullptr;
    QComboBox* cbPolCPU_ = nullptr;
    QSpinBox* spS_ = nullptr;
    QSpinBox* spQuantum_ = nullptr;
    QLineEdit* edParticiones_ = nullptr;
    QLabel* lbSuma_ = nullptr;
    QTableWidget* tablaEntrada_ = nullptr;

    // Página de simulación
    BandaEncabezado* bandaSim_ = nullptr;
    TarjetaKPI* kpiU_ = nullptr;
    TarjetaKPI* kpiFI_ = nullptr;
    TarjetaKPI* kpiFE_ = nullptr;
    TarjetaKPI* kpiL_ = nullptr;
    QLabel* lbBandaT_ = nullptr;
    QLabel* lbBandaK_ = nullptr;
    QLabel* lbBandaIFE_ = nullptr;
    QSlider* slider_ = nullptr;
    QLabel* chipT_ = nullptr;
    QLabel* chipConservacion_ = nullptr;
    QLabel* chipFE_ = nullptr;
    QPushButton* btnPlay_ = nullptr;
    QComboBox* cbVelocidad_ = nullptr;
    QCheckBox* chkAnimar_ = nullptr;
    QVariantAnimation* animacion_ = nullptr;
    QTimer* temporizador_ = nullptr;
    WidgetMemoria* wMemoria_ = nullptr;
    WidgetDona* wDona_ = nullptr;
    WidgetEvolucion* wEvolucion_ = nullptr;
    WidgetEstados* wEstados_ = nullptr;
    WidgetGantt* wGantt_ = nullptr;
    QScrollArea* scEstados_ = nullptr;
    QListWidget* bitacora_ = nullptr;
    QTableWidget* tablaEstado_ = nullptr;
    QLabel* lbColaMem_ = nullptr;
    QLabel* lbColaListos_ = nullptr;
    QLabel* lbCPU_ = nullptr;

    // Página de resultados
    BandaEncabezado* bandaRes_ = nullptr;
    TarjetaKPI* kpiT_ = nullptr;
    TarjetaKPI* kpiW_ = nullptr;
    TarjetaKPI* kpiR_ = nullptr;
    TarjetaKPI* kpiCPUuso_ = nullptr;
    TarjetaKPI* kpiFEm_ = nullptr;
    QTableWidget* tablaResultados_ = nullptr;
    QTableWidget* tablaComparacion_ = nullptr;
    WidgetBarras* wBarras_ = nullptr;
    QLabel* lbConclusion_ = nullptr;

    // Página administrador de procesos
    BandaEncabezado* bandaAdm_ = nullptr;
    TarjetaKPI* kpiAdmCPU_ = nullptr;
    TarjetaKPI* kpiAdmMem_ = nullptr;
    TarjetaKPI* kpiAdmProc_ = nullptr;
    TarjetaKPI* kpiAdmUtil_ = nullptr;
    QPushButton* pestanaProcesos_ = nullptr;
    QPushButton* pestanaRendimiento_ = nullptr;
    QStackedWidget* pilaAdm_ = nullptr;
    QTableWidget* tablaAdm_ = nullptr;
    QCheckBox* chkMostrarTodos_ = nullptr;
    TarjetaMetrica* metricaCPU_ = nullptr;
    TarjetaMetrica* metricaMem_ = nullptr;
    WidgetRendimiento* wRendimiento_ = nullptr;
    QLabel* lbDetalleRend_ = nullptr;
    QLabel* chipGantt_ = nullptr;
    int metricaElegida_ = 0;            // 0 = CPU, 1 = memoria
    std::vector<double> serieCPU_;      // % CPU (ventana) en cada t
    std::vector<double> serieMemoria_;  // % memoria usada en cada t

    // Valores de las tarjetas KPI durante la transición: U, FI, FE, L
    double kpiDesde_[4] = {0, 0, 0, 0};
    double kpiHasta_[4] = {0, 0, 0, 0};
    double kpiVisible_[4] = {0, 0, 0, 0};
    int tVisible_ = 0;

    // Modelo
    static constexpr int NUM_POLITICAS = 4;
    Simulador sim_;
    Simulador comparacion_[NUM_POLITICAS];  // misma entrada con las 4 políticas de memoria
    bool haySimulacion_ = false;
};
