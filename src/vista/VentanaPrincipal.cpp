#include "VentanaPrincipal.h"
#include "Administrador.h"
#include "Componentes.h"
#include "Graficos.h"
#include "Iconos.h"
#include "Tema.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QScrollArea>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------
// Utilidades locales
// ---------------------------------------------------------------------
static QString nombreDe(const std::vector<Proceso>& ps, int idx) {
    return (idx >= 0 && idx < (int)ps.size()) ? QString::fromStdString(ps[idx].nombre) : "—";
}

static QString porcentaje(double v) {
    return QString::number(v, 'f', 1) + "%";
}

static QTableWidgetItem* celda(const QString& texto, bool centrado = true) {
    auto* it = new QTableWidgetItem(texto);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    if (centrado) {
        it->setTextAlignment(Qt::AlignCenter);
    }
    return it;
}

static QTableWidget* nuevaTabla(const QStringList& cabeceras) {
    auto* t = new QTableWidget(0, cabeceras.size());
    t->setHorizontalHeaderLabels(cabeceras);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(40);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setShowGrid(false);
    t->setFocusPolicy(Qt::NoFocus);
    return t;
}

static void ajustarAlto(QTableWidget* t) {
    int h = t->horizontalHeader()->height() + 6;
    for (int r = 0; r < t->rowCount(); ++r) {
        h += t->rowHeight(r);
    }
    t->setFixedHeight(std::max(h, 80));
}

static QLabel* etiquetaCampo(const QString& t) {
    auto* l = new QLabel(t);
    l->setObjectName("campo");
    return l;
}

// =====================================================================
//                         CONSTRUCCIÓN
// =====================================================================
VentanaPrincipal::VentanaPrincipal(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Simulador de Gestión de Espacio Libre en Memoria");
    resize(1440, 900);

    auto* central = new QWidget;
    auto* h = new QHBoxLayout(central);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    h->addWidget(crearBarraLateral());

    auto* derecha = new QWidget;
    derecha->setObjectName("pagina");
    auto* v = new QVBoxLayout(derecha);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);
    v->addWidget(crearBarraSuperior());

    paginas_ = new QStackedWidget;
    paginas_->addWidget(envolverEnScroll(crearPaginaConfiguracion()));
    paginas_->addWidget(envolverEnScroll(crearPaginaSimulacion()));
    paginas_->addWidget(envolverEnScroll(crearPaginaAdministrador()));
    paginas_->addWidget(envolverEnScroll(crearPaginaResultados()));
    paginas_->addWidget(envolverEnScroll(crearPaginaTeoria()));
    v->addWidget(paginas_, 1);
    h->addWidget(derecha, 1);
    setCentralWidget(central);

    temporizador_ = new QTimer(this);
    connect(temporizador_, &QTimer::timeout, this, &VentanaPrincipal::avanzarAutomatico);

    // Animación central: un valor de 0 a 1 que mueve todos los gráficos a la vez
    animacion_ = new QVariantAnimation(this);
    animacion_->setStartValue(0.0);
    animacion_->setEndValue(1.0);
    animacion_->setEasingCurve(QEasingCurve::OutCubic);
    connect(animacion_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { aplicarProgreso(v.toDouble()); });

    // Atajos de teclado (solo en la página de simulación)
    auto atajo = [this](QKeySequence tecla, auto accion) {
        auto* s = new QShortcut(tecla, this);
        connect(s, &QShortcut::activated, this, [this, accion] {
            if (paginas_->currentIndex() == PagSimulacion && haySimulacion_) {
                accion();
            }
        });
    };
    atajo(QKeySequence(Qt::Key_Space), [this] { alternarReproduccion(); });
    atajo(QKeySequence(Qt::Key_Right), [this] { slider_->setValue(slider_->value() + 1); });
    atajo(QKeySequence(Qt::Key_Left), [this] { slider_->setValue(slider_->value() - 1); });
    atajo(QKeySequence(Qt::Key_Home), [this] { slider_->setValue(0); });
    atajo(QKeySequence(Qt::Key_End), [this] { slider_->setValue(slider_->maximum()); });

    // Al abrir: cargar el ejemplo y simular para que el tablero no aparezca vacío
    cargarEjemplo(false);
    simular();
    irAPagina(PagSimulacion);
}

QWidget* VentanaPrincipal::envolverEnScroll(QWidget* contenido) {
    auto* sc = new QScrollArea;
    sc->setWidgetResizable(true);
    sc->setFrameShape(QFrame::NoFrame);
    contenido->setObjectName("pagina");
    sc->setWidget(contenido);
    return sc;
}

void VentanaPrincipal::irAPagina(int pagina) {
    paginas_->setCurrentIndex(pagina);
    if (auto* b = grupoNav_->button(pagina)) {
        b->setChecked(true);
    }
}

// ---------------------------------------------------------------------
// Barra lateral
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearBarraLateral() {
    barraLateral_ = new QFrame;
    barraLateral_->setObjectName("sidebar");
    barraLateral_->setFixedWidth(232);
    auto* v = new QVBoxLayout(barraLateral_);
    v->setContentsMargins(0, 0, 0, 12);
    v->setSpacing(0);

    auto* filaLogo = new QHBoxLayout;
    filaLogo->setContentsMargins(22, 0, 0, 0);
    auto* icono = new QLabel;
    icono->setPixmap(Iconos::crear("memoria", Tema::coral, 26).pixmap(26, 26));
    auto* logo = new QLabel("Simu<b>Mem</b>");
    logo->setObjectName("logo");
    filaLogo->addWidget(icono);
    filaLogo->addSpacing(6);
    filaLogo->addWidget(logo);
    filaLogo->addStretch();
    v->addLayout(filaLogo);

    grupoNav_ = new QButtonGroup(this);
    grupoNav_->setExclusive(true);

    auto seccion = [&](const QString& t) {
        auto* l = new QLabel(t);
        l->setObjectName("seccion");
        v->addWidget(l);
    };
    auto boton = [&](int id, const QString& texto, const QString& icono, QLabel* insignia = nullptr) {
        auto* b = new QPushButton(texto);
        b->setObjectName("nav");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        QIcon ic = Iconos::crear(icono, Tema::textoSuave, 18);
        b->setIcon(ic);
        b->setIconSize(QSize(18, 18));
        if (insignia) {
            auto* hl = new QHBoxLayout(b);
            hl->setContentsMargins(0, 0, 16, 0);
            hl->addStretch();
            insignia->setFixedHeight(18);
            insignia->setAlignment(Qt::AlignCenter);
            hl->addWidget(insignia, 0, Qt::AlignVCenter);
        }
        grupoNav_->addButton(b, id);
        v->addWidget(b);
    };

    seccion("PRINCIPAL");
    insigniaProcesos_ = new QLabel("0");
    insigniaProcesos_->setObjectName("insignia");
    insigniaProcesos_->setStyleSheet("background:#02C58D;");
    boton(PagConfig, "Configuración", "ajustes", insigniaProcesos_);
    boton(PagSimulacion, "Simulación", "tablero");
    boton(PagAdministrador, "Administrador", "pulso");
    boton(PagResultados, "Resultados", "grafico");
    seccion("EXTRAS");
    auto* nuevo = new QLabel("GUÍA");
    nuevo->setObjectName("insignia");
    nuevo->setStyleSheet("background:#F5A623;");
    boton(PagTeoria, "Teoría y fórmulas", "libro", nuevo);
    v->addStretch();

    auto* pie = new QLabel("Sistemas Operativos\nGestión de memoria");
    pie->setObjectName("ayuda");
    pie->setContentsMargins(22, 0, 0, 0);
    v->addWidget(pie);

    connect(grupoNav_, &QButtonGroup::idClicked, this, [this](int id) { paginas_->setCurrentIndex(id); });
    return barraLateral_;
}

// ---------------------------------------------------------------------
// Barra superior (coral)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearBarraSuperior() {
    auto* barra = new QFrame;
    barra->setObjectName("topbar");
    barra->setFixedHeight(62);
    auto* h = new QHBoxLayout(barra);
    h->setContentsMargins(16, 0, 22, 0);
    h->setSpacing(14);

    auto* menu = new QToolButton;
    menu->setObjectName("menu");
    menu->setIcon(Iconos::crear("menu", Qt::white, 22));
    menu->setIconSize(QSize(22, 22));
    menu->setCursor(Qt::PointingHandCursor);
    connect(menu, &QToolButton::clicked, this, [this] { barraLateral_->setVisible(!barraLateral_->isVisible()); });
    h->addWidget(menu);

    auto* btnSimular = new QPushButton("  Simular");
    btnSimular->setObjectName("btnTop");
    btnSimular->setIcon(Iconos::crear("play", Qt::white, 12));
    btnSimular->setCursor(Qt::PointingHandCursor);
    connect(btnSimular, &QPushButton::clicked, this, &VentanaPrincipal::simular);
    h->addWidget(btnSimular);

    auto* btnConfig = new QPushButton("Editar procesos");
    btnConfig->setObjectName("btnTop");
    btnConfig->setCursor(Qt::PointingHandCursor);
    connect(btnConfig, &QPushButton::clicked, this, [this] { irAPagina(PagConfig); });
    h->addWidget(btnConfig);

    auto* btnExportar = new QPushButton("Exportar imagen");
    btnExportar->setObjectName("btnTop");
    btnExportar->setCursor(Qt::PointingHandCursor);
    btnExportar->setToolTip("Guarda la página actual completa como PNG (para el informe)");
    connect(btnExportar, &QPushButton::clicked, this, &VentanaPrincipal::exportarImagen);
    h->addWidget(btnExportar);
    h->addStretch();

    auto* texto = new QLabel("Simulador de gestión de espacio libre · Sistemas Operativos");
    texto->setObjectName("topTexto");
    h->addWidget(texto);
    auto* avatar = new QLabel("JR");
    avatar->setObjectName("avatar");
    avatar->setFixedSize(34, 34);
    avatar->setAlignment(Qt::AlignCenter);
    h->addWidget(avatar);
    return barra;
}

// ---------------------------------------------------------------------
// Página 1: Configuración
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaConfiguracion() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(0);

    auto* banda = new BandaEncabezado(
        "Configuración", "Defina la memoria, las políticas de asignación y de planificación, y los procesos");
    banda->setFixedHeight(84);
    v->addWidget(banda);

    auto* cuerpo = new QHBoxLayout;
    cuerpo->setContentsMargins(22, 20, 22, 0);
    cuerpo->setSpacing(20);

    // ---- Tarjeta: memoria y políticas ----
    auto* tMem = new Tarjeta("Memoria y políticas");
    tMem->setFixedWidth(380);
    auto* form = new QFormLayout;
    form->setVerticalSpacing(12);
    form->setHorizontalSpacing(14);
    form->setLabelAlignment(Qt::AlignLeft);

    cbTipo_ = new QComboBox;
    cbTipo_->addItems({"Particiones dinámicas", "Particiones fijas"});
    spS_ = new QSpinBox;
    spS_->setRange(1, 1000000);
    spS_->setValue(1000);
    spS_->setSuffix(" KB");
    edParticiones_ = new QLineEdit("100, 200, 300, 400");
    edParticiones_->setPlaceholderText("Ej.: 100, 200, 300, 400");
    lbSuma_ = new QLabel;
    lbSuma_->setObjectName("ayuda");
    lbSuma_->setWordWrap(true);
    cbPolMemoria_ = new QComboBox;
    cbPolMemoria_->addItems({"Primer Ajuste (First Fit)", "Mejor Ajuste (Best Fit)", "Peor Ajuste (Worst Fit)",
                             "Siguiente Ajuste (Next Fit)"});
    cbPolCPU_ = new QComboBox;
    cbPolCPU_->addItems(
        {"FCFS", "SJF (no expulsivo)", "SRTF (expulsivo)", "Prioridad (no expulsivo)", "Round Robin"});
    cbPolCPU_->setCurrentIndex(4);
    spQuantum_ = new QSpinBox;
    spQuantum_->setRange(1, 100);
    spQuantum_->setValue(2);

    form->addRow(etiquetaCampo("Tipo de partición"), cbTipo_);
    form->addRow(etiquetaCampo("Tamaño de memoria S"), spS_);
    form->addRow(etiquetaCampo("Particiones s_i (KB)"), edParticiones_);
    form->addRow(QString(), lbSuma_);
    form->addRow(etiquetaCampo("Política de memoria"), cbPolMemoria_);
    form->addRow(etiquetaCampo("Planificación de CPU"), cbPolCPU_);
    form->addRow(etiquetaCampo("Quantum q"), spQuantum_);
    tMem->contenido()->addLayout(form);

    auto* ayuda = new QLabel(
        "<b>Fijas:</b> S = Σ s<sub>i</sub>; un proceso ocupa toda la partición (aparece FI).<br>"
        "<b>Dinámicas:</b> el bloque se corta a la medida (FI = 0) y los huecos se fusionan al liberar.");
    ayuda->setObjectName("ayuda");
    ayuda->setWordWrap(true);
    tMem->contenido()->addSpacing(6);
    tMem->contenido()->addWidget(ayuda);
    tMem->contenido()->addStretch();

    auto* filaEj = new QHBoxLayout;
    auto* ejDin = new QPushButton("Ejemplo dinámico");
    ejDin->setObjectName("secundario");
    auto* ejFijo = new QPushButton("Ejemplo fijo");
    ejFijo->setObjectName("secundario");
    auto* ejAleatorio = new QPushButton("Aleatorio");
    ejAleatorio->setObjectName("secundario");
    ejAleatorio->setIcon(Iconos::crear("estrella", Tema::coral, 14));
    ejAleatorio->setToolTip("Genera 7 procesos al azar que caben en la memoria configurada");
    filaEj->addWidget(ejDin);
    filaEj->addWidget(ejFijo);
    filaEj->addWidget(ejAleatorio);
    tMem->contenido()->addLayout(filaEj);

    auto* btnSim = new QPushButton("  Simular");
    btnSim->setObjectName("primario");
    btnSim->setIcon(Iconos::crear("play", Qt::white, 12));
    btnSim->setCursor(Qt::PointingHandCursor);
    tMem->contenido()->addWidget(btnSim);
    cuerpo->addWidget(tMem, 0, Qt::AlignTop);

    // ---- Tarjeta: procesos ----
    auto* tProc = new Tarjeta("Procesos");
    auto* nota = new QLabel("Doble clic en una celda para editarla");
    nota->setObjectName("ayuda");
    tProc->cabecera()->addWidget(nota);

    tablaEntrada_ = nuevaTabla({"Proceso", "Tamaño m (KB)", "Llegada a", "Ráfaga r", "Prioridad π"});
    tablaEntrada_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed |
                                   QAbstractItemView::AnyKeyPressed);
    tablaEntrada_->setFocusPolicy(Qt::StrongFocus);
    tablaEntrada_->setMinimumHeight(380);
    tProc->contenido()->addWidget(tablaEntrada_);

    auto* filaBtn = new QHBoxLayout;
    auto* bAgregar = new QPushButton("  Agregar proceso");
    bAgregar->setObjectName("primario");
    bAgregar->setIcon(Iconos::crear("mas", Qt::white, 12));
    auto* bEliminar = new QPushButton("  Eliminar seleccionado");
    bEliminar->setObjectName("secundario");
    bEliminar->setIcon(Iconos::crear("basura", Tema::coral, 14));
    auto* bLimpiar = new QPushButton("Limpiar todo");
    bLimpiar->setObjectName("secundario");
    filaBtn->addWidget(bAgregar);
    filaBtn->addWidget(bEliminar);
    filaBtn->addStretch();
    filaBtn->addWidget(bLimpiar);
    tProc->contenido()->addLayout(filaBtn);
    cuerpo->addWidget(tProc, 1);
    v->addLayout(cuerpo);
    v->addStretch();

    // ---- Conexiones ----
    connect(cbTipo_, &QComboBox::currentIndexChanged, this, [this] { actualizarControlesConfig(); });
    connect(cbPolCPU_, &QComboBox::currentIndexChanged, this, [this] { actualizarControlesConfig(); });
    connect(edParticiones_, &QLineEdit::textChanged, this, [this] { actualizarControlesConfig(); });
    connect(ejDin, &QPushButton::clicked, this, [this] { cargarEjemplo(false); });
    connect(ejFijo, &QPushButton::clicked, this, [this] { cargarEjemplo(true); });
    connect(ejAleatorio, &QPushButton::clicked, this, &VentanaPrincipal::generarAleatorio);
    connect(btnSim, &QPushButton::clicked, this, &VentanaPrincipal::simular);
    connect(bAgregar, &QPushButton::clicked, this, [this] {
        int n = tablaEntrada_->rowCount() + 1;
        agregarFilaProceso(QString("P%1").arg(n), 100, 0, 3, 1);
    });
    connect(bEliminar, &QPushButton::clicked, this, [this] {
        int r = tablaEntrada_->currentRow();
        if (r >= 0) {
            tablaEntrada_->removeRow(r);
        }
        insigniaProcesos_->setText(QString::number(tablaEntrada_->rowCount()));
    });
    connect(bLimpiar, &QPushButton::clicked, this, [this] {
        tablaEntrada_->setRowCount(0);
        insigniaProcesos_->setText("0");
    });

    actualizarControlesConfig();
    return pagina;
}

void VentanaPrincipal::actualizarControlesConfig() {
    bool fija = cbTipo_->currentIndex() == 1;
    spS_->setEnabled(!fija);
    edParticiones_->setEnabled(fija);
    spQuantum_->setEnabled(cbPolCPU_->currentIndex() == 4);

    int suma = 0;
    const QStringList partes = edParticiones_->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
    for (const QString& s : partes) {
        suma += s.toInt();
    }
    lbSuma_->setText(
        fija ? QString("S = Σ s<sub>i</sub> = <b>%1 KB</b> (%2 particiones)").arg(suma).arg(partes.size())
             : QString("En dinámicas no se usan particiones predefinidas"));
}

void VentanaPrincipal::agregarFilaProceso(const QString& nombre, int m, int a, int r, int prioridad) {
    int fila = tablaEntrada_->rowCount();
    tablaEntrada_->insertRow(fila);
    auto* itNombre = new QTableWidgetItem(nombre);
    itNombre->setTextAlignment(Qt::AlignCenter);
    tablaEntrada_->setItem(fila, 0, itNombre);
    const int valores[] = {m, a, r, prioridad};
    for (int c = 0; c < 4; ++c) {
        auto* it = new QTableWidgetItem;
        it->setData(Qt::EditRole, valores[c]);  // int → el editor es un QSpinBox
        it->setTextAlignment(Qt::AlignCenter);
        tablaEntrada_->setItem(fila, c + 1, it);
    }
    insigniaProcesos_->setText(QString::number(tablaEntrada_->rowCount()));
}

void VentanaPrincipal::cargarEjemplo(bool fijo) {
    tablaEntrada_->setRowCount(0);
    // nombre, m_j, a_j, r_j, pi_j
    agregarFilaProceso("P1", 200, 0, 2, 2);
    agregarFilaProceso("P2", 300, 1, 2, 2);
    agregarFilaProceso("P3", 200, 3, 2, 5);
    agregarFilaProceso("P4", 350, 3, 3, 5);
    agregarFilaProceso("P5", 400, 3, 2, 4);
    agregarFilaProceso("P6", 150, 5, 4, 5);
    agregarFilaProceso("P7", 50, 6, 4, 5);

    cbTipo_->setCurrentIndex(fijo ? 1 : 0);
    spS_->setValue(1000);
    edParticiones_->setText("100, 200, 300, 400");
    cbPolMemoria_->setCurrentIndex(fijo ? 1 : 0);
    cbPolCPU_->setCurrentIndex(4);
    spQuantum_->setValue(2);
    actualizarControlesConfig();
}

bool VentanaPrincipal::leerEntrada(ConfigSimulacion& cfg, std::vector<Proceso>& ps, QString& error) const {
    cfg.tipo = cbTipo_->currentIndex() == 1 ? TipoParticion::Fija : TipoParticion::Dinamica;
    cfg.S = spS_->value();
    cfg.politicaMemoria = static_cast<Politica>(cbPolMemoria_->currentIndex());
    cfg.politicaCPU = static_cast<PoliticaCPU>(cbPolCPU_->currentIndex());
    cfg.quantum = spQuantum_->value();
    cfg.particiones.clear();
    if (cfg.tipo == TipoParticion::Fija) {
        const QStringList partes =
            edParticiones_->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
        for (const QString& s : partes) {
            bool ok = false;
            int v = s.toInt(&ok);
            if (!ok || v <= 0) {
                error = "Partición inválida: \"" + s + "\"";
                return false;
            }
            cfg.particiones.push_back(v);
        }
    }

    ps.clear();
    for (int r = 0; r < tablaEntrada_->rowCount(); ++r) {
        auto valor = [&](int c) {
            return tablaEntrada_->item(r, c) ? tablaEntrada_->item(r, c)->data(Qt::EditRole).toInt() : 0;
        };
        Proceso p;
        QString nom = tablaEntrada_->item(r, 0) ? tablaEntrada_->item(r, 0)->text().trimmed() : QString();
        p.nombre = (nom.isEmpty() ? QString("P%1").arg(r + 1) : nom).toStdString();
        p.tamanio = valor(1);
        p.llegada = valor(2);
        p.rafaga = valor(3);
        p.prioridad = valor(4);
        ps.push_back(p);
    }
    if (ps.empty()) {
        error = "Agregue al menos un proceso.";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------
// Página 2: Simulación (tablero)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaSimulacion() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);

    // ---- Banda con KPIs ----
    bandaSim_ = new BandaEncabezado("Simulación", "—");
    bandaSim_->setSolape(52);
    auto datoBanda = [&](QLabel*& valor, const QString& etiqueta) {
        auto* c = new QVBoxLayout;
        c->setSpacing(0);
        valor = new QLabel("—");
        valor->setObjectName("datoBanda");
        valor->setAlignment(Qt::AlignRight);
        auto* e = new QLabel(etiqueta);
        e->setObjectName("etiquetaBanda");
        e->setAlignment(Qt::AlignRight);
        c->addWidget(valor);
        c->addWidget(e);
        bandaSim_->derecha()->addLayout(c);
    };
    datoBanda(lbBandaT_, "INSTANTE t");
    datoBanda(lbBandaK_, "HUECOS k");
    datoBanda(lbBandaIFE_, "ÍNDICE FE");

    kpiU_ = new TarjetaKPI("Usado", "U", TarjetaKPI::Forma::Cubo);
    kpiFI_ = new TarjetaKPI("Fragmentación interna", "FI", TarjetaKPI::Forma::Capas);
    kpiFE_ = new TarjetaKPI("Fragmentación externa", "FE", TarjetaKPI::Forma::Diamante);
    kpiL_ = new TarjetaKPI("Libre", "L", TarjetaKPI::Forma::Check);
    for (auto* k : {kpiU_, kpiFI_, kpiFE_, kpiL_}) {
        bandaSim_->filaKPI()->addWidget(k);
    }
    v->addWidget(bandaSim_);

    auto* cuerpo = new QVBoxLayout;
    cuerpo->setContentsMargins(22, 0, 22, 0);
    cuerpo->setSpacing(20);

    // ---- Controles de tiempo ----
    auto* tCtrl = new Tarjeta("Línea de tiempo");
    chipConservacion_ = new QLabel;
    chipConservacion_->setObjectName("chipOk");
    chipFE_ = new QLabel;
    chipFE_->setObjectName("chip");
    tCtrl->cabecera()->addWidget(chipFE_);
    tCtrl->cabecera()->addSpacing(8);
    tCtrl->cabecera()->addWidget(chipConservacion_);

    auto* fila = new QHBoxLayout;
    fila->setSpacing(8);
    auto ctrl = [&](const QString& icono, const QString& tip) {
        auto* b = new QPushButton;
        b->setObjectName("control");
        b->setIcon(Iconos::crear(icono, Tema::texto, 14));
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        fila->addWidget(b);
        return b;
    };
    auto* bInicio = ctrl("inicio", "Primer instante");
    auto* bAnt = ctrl("anterior", "Instante anterior");
    btnPlay_ = new QPushButton("  Reproducir");
    btnPlay_->setObjectName("primario");
    btnPlay_->setIcon(Iconos::crear("play", Qt::white, 12));
    btnPlay_->setCursor(Qt::PointingHandCursor);
    btnPlay_->setFixedWidth(130);
    fila->addWidget(btnPlay_);
    auto* bSig = ctrl("siguiente", "Instante siguiente");
    auto* bFin = ctrl("fin", "Último instante");
    fila->addSpacing(10);
    chipT_ = new QLabel("t = 0");
    chipT_->setObjectName("chipT");
    chipT_->setMinimumWidth(92);
    chipT_->setAlignment(Qt::AlignCenter);
    fila->addWidget(chipT_);
    slider_ = new QSlider(Qt::Horizontal);
    slider_->setCursor(Qt::PointingHandCursor);
    fila->addWidget(slider_, 1);
    fila->addSpacing(10);
    fila->addWidget(etiquetaCampo("Velocidad"));
    cbVelocidad_ = new QComboBox;
    cbVelocidad_->addItems({"0.5×", "1×", "2×", "4×"});
    cbVelocidad_->setCurrentIndex(1);
    fila->addWidget(cbVelocidad_);
    fila->addSpacing(6);
    chkAnimar_ = new QCheckBox("Animar transiciones");
    chkAnimar_->setChecked(true);
    chkAnimar_->setCursor(Qt::PointingHandCursor);
    fila->addWidget(chkAnimar_);
    tCtrl->contenido()->addLayout(fila);
    auto* atajos = new QLabel("Atajos:  Espacio = reproducir/pausa   ·   ← → = instante anterior/siguiente   ·   "
                              "Inicio / Fin = primer / último instante");
    atajos->setObjectName("ayuda");
    tCtrl->contenido()->addWidget(atajos);
    cuerpo->addWidget(tCtrl);
    slider_->setFocusPolicy(Qt::NoFocus);

    connect(slider_, &QSlider::valueChanged, this, &VentanaPrincipal::mostrarInstante);
    connect(bInicio, &QPushButton::clicked, this, [this] { slider_->setValue(0); });
    connect(bAnt, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->value() - 1); });
    connect(bSig, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->value() + 1); });
    connect(bFin, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->maximum()); });
    connect(btnPlay_, &QPushButton::clicked, this, &VentanaPrincipal::alternarReproduccion);
    connect(cbVelocidad_, &QComboBox::currentIndexChanged, this, [this] {
        if (temporizador_->isActive()) {
            alternarReproduccion();
            alternarReproduccion();
        }
    });

    // ---- Fila 1: mapa de memoria + dona ----
    auto* f1 = new QHBoxLayout;
    f1->setSpacing(20);
    auto* tMapa = new Tarjeta("Mapa de memoria en el instante t");
    wMemoria_ = new WidgetMemoria;
    tMapa->contenido()->addWidget(wMemoria_);
    f1->addWidget(tMapa, 3);
    auto* tDona = new Tarjeta("Distribución de S");
    wDona_ = new WidgetDona;
    tDona->contenido()->addWidget(wDona_);
    f1->addWidget(tDona, 1);
    cuerpo->addLayout(f1);

    // ---- Fila 2: evolución + bitácora ----
    auto* f2 = new QHBoxLayout;
    f2->setSpacing(20);
    auto* tEvo = new Tarjeta("Evolución de la memoria en el tiempo");
    auto* notaEvo = new QLabel("Clic en el gráfico para saltar a ese instante");
    notaEvo->setObjectName("ayuda");
    tEvo->cabecera()->addWidget(notaEvo);
    wEvolucion_ = new WidgetEvolucion;
    tEvo->contenido()->addWidget(wEvolucion_);
    f2->addWidget(tEvo, 3);
    auto* tBit = new Tarjeta("Bitácora de eventos");
    bitacora_ = new QListWidget;
    bitacora_->setObjectName("bitacora");
    bitacora_->setIconSize(QSize(12, 12));
    bitacora_->setWordWrap(true);
    tBit->contenido()->addWidget(bitacora_);
    tBit->setFixedHeight(330);
    f2->addWidget(tBit, 2);
    cuerpo->addLayout(f2);
    connect(wEvolucion_, &WidgetEvolucion::instanteElegido, slider_, &QSlider::setValue);

    // ---- Fila 3: diagrama de Gantt de la CPU ----
    auto* tGantt = new Tarjeta("Diagrama de Gantt de la CPU");
    auto* notaGantt = new QLabel("Cada tramo es el proceso que usa la CPU · clic para saltar");
    notaGantt->setObjectName("ayuda");
    tGantt->cabecera()->addWidget(notaGantt);
    tGantt->cabecera()->addSpacing(10);
    chipGantt_ = new QLabel;
    chipGantt_->setObjectName("chip");
    tGantt->cabecera()->addWidget(chipGantt_);
    wGantt_ = new WidgetGantt;
    tGantt->contenido()->addWidget(wGantt_);
    cuerpo->addWidget(tGantt);
    connect(wGantt_, &WidgetGantt::instanteElegido, slider_, &QSlider::setValue);

    // ---- Fila 4: diagrama de estados ----
    auto* tEst = new Tarjeta("Diagrama de estados de los procesos");
    auto* notaEst = new QLabel("Cada columna es un instante t · clic para saltar");
    notaEst->setObjectName("ayuda");
    tEst->cabecera()->addWidget(notaEst);
    wEstados_ = new WidgetEstados;
    auto* scEst = new QScrollArea;
    scEst->setWidgetResizable(true);
    scEst->setFrameShape(QFrame::NoFrame);
    scEst->setWidget(wEstados_);
    scEst->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scEstados_ = scEst;
    tEst->contenido()->addWidget(scEst);
    cuerpo->addWidget(tEst);
    connect(wEstados_, &WidgetEstados::instanteElegido, slider_, &QSlider::setValue);

    // ---- Fila 5: tabla de procesos en t + colas ----
    auto* f4 = new QHBoxLayout;
    f4->setSpacing(20);
    auto* tTab = new Tarjeta("Procesos en el instante t");
    tablaEstado_ = nuevaTabla(
        {"Proceso", "m (KB)", "Llegada", "Ráfaga", "Restante ρ(t)", "Estado", "Bloque [d, d+s)", "FI del bloque"});
    tablaEstado_->setItemDelegateForColumn(0, new DelegadoProceso(tablaEstado_));
    tablaEstado_->setItemDelegateForColumn(5, new DelegadoEstado(tablaEstado_));
    tablaEstado_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tTab->contenido()->addWidget(tablaEstado_);
    f4->addWidget(tTab, 3);

    auto* tColas = new Tarjeta("Colas del sistema");
    auto colaFila = [&](const QString& titulo, const QString& ayuda, QLabel*& lb) {
        auto* t = new QLabel(titulo);
        t->setObjectName("tituloTarjeta");
        t->setStyleSheet("font-size:13px;");
        auto* a = new QLabel(ayuda);
        a->setObjectName("ayuda");
        lb = new QLabel("—");
        lb->setWordWrap(true);
        lb->setTextFormat(Qt::RichText);
        tColas->contenido()->addWidget(t);
        tColas->contenido()->addWidget(a);
        tColas->contenido()->addWidget(lb);
        tColas->contenido()->addSpacing(8);
    };
    colaFila("CPU", "Proceso en ejecución", lbCPU_);
    colaFila("R(t) · cola de listos", "Cargados en memoria, esperando CPU", lbColaListos_);
    colaFila("Q_mem(t) · cola de memoria", "Llegaron pero C_j = ∅ (no hay hueco)", lbColaMem_);
    tColas->contenido()->addStretch();
    f4->addWidget(tColas, 1);
    cuerpo->addLayout(f4);

    v->addLayout(cuerpo);
    v->addStretch(1);
    return pagina;
}

// ---------------------------------------------------------------------
// Página 3: Resultados y comparación
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaResultados() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);

    bandaRes_ = new BandaEncabezado("Resultados", "Métricas finales por proceso y comparación de políticas");
    bandaRes_->setSolape(52);
    kpiT_ = new TarjetaKPI("Retorno medio", "T̄", TarjetaKPI::Forma::Cubo);
    kpiW_ = new TarjetaKPI("Espera media", "W̄", TarjetaKPI::Forma::Capas);
    kpiR_ = new TarjetaKPI("Respuesta media", "R̄", TarjetaKPI::Forma::Cubo);
    kpiCPUuso_ = new TarjetaKPI("Uso de CPU", "CPU", TarjetaKPI::Forma::Diamante);
    kpiFEm_ = new TarjetaKPI("FE media", "FE", TarjetaKPI::Forma::Check);
    for (auto* k : {kpiT_, kpiW_, kpiR_, kpiCPUuso_, kpiFEm_}) {
        bandaRes_->filaKPI()->addWidget(k);
    }
    v->addWidget(bandaRes_);

    auto* cuerpo = new QVBoxLayout;
    cuerpo->setContentsMargins(22, 0, 22, 0);
    cuerpo->setSpacing(20);

    auto* tRes = new Tarjeta("Resultados por proceso");
    auto* f =
        new QLabel("T = f − a   ·   W = T − r   ·   R = 1ª CPU − a   (W incluye la espera por memoria y por CPU)");
    f->setObjectName("ayuda");
    tRes->cabecera()->addWidget(f);
    tablaResultados_ = nuevaTabla({"Proceso", "m (KB)", "Llegada a", "Ráfaga r", "Prioridad π", "Carga", "1ª CPU",
                                   "Fin f", "Retorno T", "Espera W", "Respuesta R", "Estado"});
    tablaResultados_->setItemDelegateForColumn(0, new DelegadoProceso(tablaResultados_));
    tablaResultados_->setItemDelegateForColumn(11, new DelegadoEstado(tablaResultados_));
    tablaResultados_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaResultados_->horizontalHeader()->setSectionResizeMode(11, QHeaderView::ResizeToContents);
    tRes->contenido()->addWidget(tablaResultados_);
    cuerpo->addWidget(tRes);

    auto* fila = new QHBoxLayout;
    fila->setSpacing(20);
    auto* tComp = new Tarjeta("Comparación de políticas de memoria (misma entrada)");
    auto* notaComp = new QLabel("Promedios sobre todos los instantes t");
    notaComp->setObjectName("ayuda");
    tComp->cabecera()->addWidget(notaComp);
    tablaComparacion_ =
        nuevaTabla({"Política", "%U", "%FI", "%FE", "%FE máx.", "t con FE", "T̄", "W̄", "%CPU", "t total"});
    tablaComparacion_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaComparacion_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tComp->contenido()->addWidget(tablaComparacion_);
    lbConclusion_ = new QLabel;
    lbConclusion_->setWordWrap(true);
    lbConclusion_->setTextFormat(Qt::RichText);
    lbConclusion_->setStyleSheet("background:#FDF2F2; border-left:3px solid #F16C69; padding:10px 12px;");
    lbConclusion_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    tComp->contenido()->addWidget(lbConclusion_);
    fila->addWidget(tComp, 3);

    auto* tBar = new Tarjeta("Fragmentación media por política");
    wBarras_ = new WidgetBarras;
    tBar->contenido()->addWidget(wBarras_);
    fila->addWidget(tBar, 2);
    cuerpo->addLayout(fila);

    v->addLayout(cuerpo);
    v->addStretch(1);
    return pagina;
}

// ---------------------------------------------------------------------
// Página 4: Teoría (apoyo para la exposición)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaTeoria() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);
    auto* banda = new BandaEncabezado("Teoría y fórmulas", "Resumen del formulario para la exposición");
    banda->setFixedHeight(84);
    v->addWidget(banda);

    auto* grid = new QGridLayout;
    grid->setContentsMargins(22, 0, 22, 0);
    grid->setSpacing(20);

    auto tarjeta = [&](int fila, int col, const QString& titulo, const QString& html) {
        auto* t = new Tarjeta(titulo);
        auto* l = new QLabel(html);
        l->setObjectName("formula");
        l->setWordWrap(true);
        l->setTextFormat(Qt::RichText);
        t->contenido()->addWidget(l);
        t->contenido()->addStretch();
        grid->addWidget(t, fila, col);
    };

    tarjeta(0, 0, "Candidatos y políticas de asignación",
            "<p><b>C<sub>j</sub> = { i | h<sub>i</sub> ≥ m<sub>j</sub> }</b> &nbsp;— huecos donde cabe "
            "p<sub>j</sub></p>"
            "<p><b>Primer Ajuste:</b> i* = min{ i ∈ C<sub>j</sub> }<br>"
            "<b>Mejor Ajuste:</b> i* = argmin<sub>i∈C<sub>j</sub></sub> (h<sub>i</sub> − m<sub>j</sub>)<br>"
            "<b>Peor Ajuste:</b> i* = argmax<sub>i∈C<sub>j</sub></sub> h<sub>i</sub><br>"
            "<b>Siguiente Ajuste:</b> i* = min{ i ∈ C<sub>j</sub> | i ≥ u }; si no hay, min C<sub>j</sub> "
            "(u = donde quedó la última asignación)</p>"
            "<p style='color:#8A94A6'>Si C<sub>j</sub> = ∅ el proceso espera en Q<sub>mem</sub>. "
            "min devuelve un valor; argmin devuelve <i>dónde</i> está.</p>");
    tarjeta(0, 1, "Particiones fijas vs. dinámicas",
            "<p><b>Fijas:</b> S = Σ s<sub>i</sub>. El proceso ocupa la partición completa.<br>"
            "FI = Σ<sub>ocupadas</sub> (s<sub>i</sub> − m<sub>j(i)</sub>)</p>"
            "<p><b>Dinámicas:</b> s<sub>i</sub> = m<sub>j(i)</sub> ⇒ FI = 0.<br>"
            "<b>División:</b> [d, d+h) → [d, d+m) ∪ [d+m, d+h)<br>"
            "<b>Fusión:</b> si d<sub>a</sub> + h<sub>a</sub> = d<sub>b</sub> ⇒ [d<sub>a</sub>, d<sub>a</sub> + "
            "h<sub>a</sub> + h<sub>b</sub>)</p>");
    tarjeta(1, 0, "Fragmentación externa",
            "<p>FE para p<sub>j</sub> ⇔ <b>C<sub>j</sub> = ∅ ∧ L(t) ≥ m<sub>j</sub></b></p>"
            "<p>FE(t) = L(t) si algún proceso de Q<sub>mem</sub> cumple la condición; si no, 0.</p>"
            "<p>Índice: IFE(t) = 1 − max h<sub>i</sub> / L(t) &nbsp;(0 = todo junto, →1 = disperso)</p>"
            "<p style='color:#8A94A6'>Ocurre en fijas y en dinámicas (efecto tablero de ajedrez).</p>");
    tarjeta(1, 1, "Indicadores y verificación",
            "<p><b>S = U(t) + FI(t) + L(t)</b> &nbsp;— si no se cumple, hay un error.</p>"
            "<p>%X(t) = X(t) / S · 100 &nbsp;para X ∈ {U, FI, L, FE}<br>"
            "%U + %FI + %L = 100 %</p>"
            "<p style='color:#8A94A6'>FE no se suma aparte: es una parte de L que no se puede usar.</p>");
    tarjeta(2, 0, "Planificación de CPU",
            "<p>FCFS: argmin a<sub>j</sub> · SJF: argmin r<sub>j</sub> · SRTF: argmin ρ<sub>j</sub>(t)<br>"
            "Prioridad: argmin π<sub>j</sub> · Round Robin: turno con quantum q</p>"
            "<p>T<sub>j</sub> = f<sub>j</sub> − a<sub>j</sub> &nbsp;·&nbsp; W<sub>j</sub> = T<sub>j</sub> − "
            "r<sub>j</sub>"
            " &nbsp;·&nbsp; R<sub>j</sub> = (1ª vez en CPU) − a<sub>j</sub></p>"
            "<p><b>Uso de CPU:</b> U<sub>CPU</sub> = Σ r<sub>j</sub> / t<sub>fin</sub> · 100 "
            "&nbsp;(tiempo ocupado / tiempo total)</p>"
            "<p style='color:#8A94A6'>El diagrama de Gantt muestra qué proceso usa la CPU en cada intervalo [t, "
            "t+1).</p>");
    tarjeta(2, 1, "Ciclo en cada instante t",
            "<ol><li>Llegadas (a<sub>j</sub> = t) → Q<sub>mem</sub></li>"
            "<li>Asignación de memoria con la política elegida</li>"
            "<li>Planificación de CPU sobre R(t)</li>"
            "<li>Métricas e instantánea (se grafica)</li>"
            "<li>Ejecutar 1 unidad; si ρ<sub>j</sub> = 0, liberar y fusionar</li></ol>");
    v->addLayout(grid);
    v->addStretch();
    return pagina;
}

// ---------------------------------------------------------------------
// Página 3: Administrador de procesos (como el de Windows)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaAdministrador() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);

    bandaAdm_ =
        new BandaEncabezado("Administrador de procesos",
                            "Procesos y rendimiento en el instante t (se actualiza con la línea de tiempo)");
    bandaAdm_->setSolape(52);
    kpiAdmCPU_ = new TarjetaKPI("CPU", "CPU", TarjetaKPI::Forma::Diamante);
    kpiAdmMem_ = new TarjetaKPI("Memoria", "MEM", TarjetaKPI::Forma::Cubo);
    kpiAdmProc_ = new TarjetaKPI("Procesos", "PROC", TarjetaKPI::Forma::Capas);
    kpiAdmUtil_ = new TarjetaKPI("Utilización de CPU", "U", TarjetaKPI::Forma::Check);
    for (auto* k : {kpiAdmCPU_, kpiAdmMem_, kpiAdmProc_, kpiAdmUtil_}) {
        bandaAdm_->filaKPI()->addWidget(k);
    }
    v->addWidget(bandaAdm_);

    auto* cuerpo = new QVBoxLayout;
    cuerpo->setContentsMargins(22, 0, 22, 0);
    cuerpo->setSpacing(20);

    auto* tarjeta = new Tarjeta("Administrador de procesos");
    // Pestañas (botones que se excluyen entre sí)
    pestanaProcesos_ = new QPushButton("Procesos");
    pestanaRendimiento_ = new QPushButton("Rendimiento");
    auto* grupo = new QButtonGroup(this);
    for (QPushButton* b : {pestanaProcesos_, pestanaRendimiento_}) {
        b->setObjectName("control");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumWidth(110);
        grupo->addButton(b);
        tarjeta->cabecera()->addWidget(b);
    }
    pestanaProcesos_->setChecked(true);

    pilaAdm_ = new QStackedWidget;

    // ---- Pestaña Procesos ----
    auto* panelProcesos = new QWidget;
    auto* vp = new QVBoxLayout(panelProcesos);
    vp->setContentsMargins(0, 0, 0, 0);
    auto* filaOpciones = new QHBoxLayout;
    auto* nota =
        new QLabel("CPU = % de uso en los últimos 5 instantes (el total incluye procesos que ya terminaron) · "
                   "clic en un encabezado para ordenar");
    nota->setObjectName("ayuda");
    chkMostrarTodos_ = new QCheckBox("Mostrar también no llegados y terminados");
    chkMostrarTodos_->setCursor(Qt::PointingHandCursor);
    filaOpciones->addWidget(nota);
    filaOpciones->addStretch();
    filaOpciones->addWidget(chkMostrarTodos_);
    vp->addLayout(filaOpciones);
    tablaAdm_ = nuevaTabla(
        {"Nombre", "Estado", "CPU", "Memoria (KB)", "Memoria", "Tiempo de CPU", "Restante", "Bloque [d, d+s)"});
    tablaAdm_->setItemDelegateForColumn(0, new DelegadoProceso(tablaAdm_));
    tablaAdm_->setItemDelegateForColumn(1, new DelegadoEstado(tablaAdm_));
    tablaAdm_->setItemDelegateForColumn(2, new DelegadoBarra(tablaAdm_));
    tablaAdm_->setItemDelegateForColumn(4, new DelegadoBarra(tablaAdm_));
    tablaAdm_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaAdm_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tablaAdm_->horizontalHeader()->setMinimumHeight(52);
    tablaAdm_->horizontalHeader()->setSortIndicatorShown(true);
    tablaAdm_->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    tablaAdm_->setMinimumHeight(360);
    vp->addWidget(tablaAdm_);
    pilaAdm_->addWidget(panelProcesos);

    // ---- Pestaña Rendimiento ----
    auto* panelRend = new QWidget;
    auto* hr = new QHBoxLayout(panelRend);
    hr->setContentsMargins(0, 4, 0, 0);
    hr->setSpacing(20);
    auto* lista = new QVBoxLayout;
    lista->setSpacing(10);
    metricaCPU_ = new TarjetaMetrica("CPU", Tema::cian);
    metricaMem_ = new TarjetaMetrica("Memoria", Tema::coral);
    metricaCPU_->setAlClic([this] { seleccionarMetrica(0); });
    metricaMem_->setAlClic([this] { seleccionarMetrica(1); });
    lista->addWidget(metricaCPU_);
    lista->addWidget(metricaMem_);
    lista->addStretch();
    hr->addLayout(lista);
    auto* derecha = new QVBoxLayout;
    wRendimiento_ = new WidgetRendimiento;
    derecha->addWidget(wRendimiento_);
    lbDetalleRend_ = new QLabel;
    lbDetalleRend_->setTextFormat(Qt::RichText);
    derecha->addWidget(lbDetalleRend_);
    hr->addLayout(derecha, 1);
    pilaAdm_->addWidget(panelRend);

    tarjeta->contenido()->addWidget(pilaAdm_);
    cuerpo->addWidget(tarjeta);
    v->addLayout(cuerpo);
    v->addStretch(1);

    connect(pestanaProcesos_, &QPushButton::clicked, this, [this] { pilaAdm_->setCurrentIndex(0); });
    connect(pestanaRendimiento_, &QPushButton::clicked, this, [this] { pilaAdm_->setCurrentIndex(1); });
    connect(chkMostrarTodos_, &QCheckBox::toggled, this, [this] { actualizarAdministrador(tVisible_); });
    return pagina;
}

void VentanaPrincipal::seleccionarMetrica(int cual) {
    metricaElegida_ = cual;
    metricaCPU_->setSeleccionada(cual == 0);
    metricaMem_->setSeleccionada(cual == 1);
    if (cual == 0) {
        wRendimiento_->setSerie("CPU", "% de uso (ventana de los últimos 5 instantes)", serieCPU_, Tema::cian);
    } else {
        wRendimiento_->setSerie("Memoria", "% de S ocupado por procesos (U / S)", serieMemoria_, Tema::coral);
    }
    if (haySimulacion_) {
        actualizarAdministrador(tVisible_);
    }
}

void VentanaPrincipal::actualizarAdministrador(int t) {
    if (!haySimulacion_ || t < 0 || t >= (int)sim_.instantes().size()) {
        return;
    }
    const Instantanea& s = sim_.instantes()[t];
    const auto& ps = sim_.procesos();
    const ConfigSimulacion& cfg = sim_.config();

    // ---- Conteos ----
    int enMemoria = 0;
    int enSistema = 0;
    for (Estado e : s.estados) {
        if (e == Estado::Listo || e == Estado::Ejecutando) {
            ++enMemoria;
        }
        if (e == Estado::Listo || e == Estado::Ejecutando || e == Estado::EsperandoMemoria) {
            ++enSistema;
        }
    }
    QString enCPU = (s.enCPU >= 0) ? nombreDe(ps, s.enCPU) : QString("ociosa");

    // ---- Tarjetas KPI ----
    kpiAdmCPU_->setValor(porcentaje(s.pctCPU), enCPU, "últimos 5 instantes");
    kpiAdmMem_->setValor(QString("%1 KB").arg(s.U), porcentaje(s.pct(s.U)), QString("de S = %1 KB").arg(s.S));
    kpiAdmProc_->setValor(QString("%1 / %2").arg(enMemoria).arg(ps.size()), "en memoria",
                          QString("%1 esperando memoria").arg(s.colaMemoria.size()));
    QString util = (t > 0) ? porcentaje(s.pctCPUAcumulado) : QString("—");
    kpiAdmUtil_->setValor(util, QString("%1 / %2").arg(s.cpuOcupado).arg(t), "ocupada / transcurrido");

    // ---- Pestaña Procesos ----
    tablaAdm_->setSortingEnabled(false);
    tablaAdm_->setHorizontalHeaderItem(2, new QTableWidgetItem(QString("CPU\n%1").arg(porcentaje(s.pctCPU))));
    tablaAdm_->setHorizontalHeaderItem(4,
                                       new QTableWidgetItem(QString("Memoria\n%1").arg(porcentaje(s.pct(s.U)))));
    for (int j = 0; j < (int)ps.size(); ++j) {
        const Proceso& p = ps[j];
        Estado e = s.estados[j];

        auto* nom = new ItemNumerico(j + 1, QString::fromStdString(p.nombre));
        nom->setData(DelegadoProceso::RolPid, j + 1);
        tablaAdm_->setItem(j, 0, nom);

        auto* est = new ItemNumerico(static_cast<int>(e), "");
        est->setData(DelegadoEstado::RolEstado, static_cast<int>(e));
        tablaAdm_->setItem(j, 1, est);

        double cpu = s.pctCPUProceso[j];
        auto* itCpu = new ItemNumerico(cpu, "");
        itCpu->setData(DelegadoBarra::RolValor, cpu);
        itCpu->setData(DelegadoBarra::RolTexto, porcentaje(cpu));
        tablaAdm_->setItem(j, 2, itCpu);

        int kb = 0;
        int inicioBloque = -1;
        QString bloque = "—";
        for (const Bloque& b : s.bloques) {
            if (b.pid == p.pid) {
                kb = b.tamanio;  // lo que ocupa en memoria (en fijas incluye la FI)
                inicioBloque = b.inicio;
                bloque = QString("[%1, %2)").arg(b.inicio).arg(b.fin());
            }
        }
        tablaAdm_->setItem(j, 3, new ItemNumerico(kb, kb > 0 ? QString::number(kb) : "—"));
        double pctMem = (s.S > 0) ? 100.0 * kb / s.S : 0.0;
        auto* itMem = new ItemNumerico(pctMem, "");
        itMem->setData(DelegadoBarra::RolValor, pctMem);
        itMem->setData(DelegadoBarra::RolTexto, porcentaje(pctMem));
        tablaAdm_->setItem(j, 4, itMem);

        int usado = p.rafaga - s.restantes[j];
        tablaAdm_->setItem(j, 5, new ItemNumerico(usado, QString("%1 / %2").arg(usado).arg(p.rafaga)));
        tablaAdm_->setItem(j, 6, new ItemNumerico(s.restantes[j], QString::number(s.restantes[j])));
        // Ordena por dirección de inicio; los que no están en memoria van al final
        double ordenBloque = (inicioBloque >= 0) ? inicioBloque : 1e9;
        tablaAdm_->setItem(j, 7, new ItemNumerico(ordenBloque, bloque));
    }
    tablaAdm_->setSortingEnabled(true);

    // Como en Windows: por defecto solo los procesos que están en el sistema
    bool todos = chkMostrarTodos_->isChecked();
    for (int fila = 0; fila < tablaAdm_->rowCount(); ++fila) {
        int idx = tablaAdm_->item(fila, 0)->data(DelegadoProceso::RolPid).toInt() - 1;
        Estado e = s.estados[idx];
        bool visible = todos || e == Estado::Listo || e == Estado::Ejecutando || e == Estado::EsperandoMemoria;
        tablaAdm_->setRowHidden(fila, !visible);
    }

    // ---- Pestaña Rendimiento ----
    QString detalleCPU = QString("%1 · %2").arg(porcentaje(s.pctCPU)).arg(enCPU);
    metricaCPU_->setDatos(&serieCPU_, t, detalleCPU, QString::fromStdString(nombrePoliticaCPU(cfg.politicaCPU)));
    QString detalleMem = QString("%1 · %2 KB").arg(porcentaje(s.pct(s.U))).arg(s.U);
    metricaMem_->setDatos(&serieMemoria_, t, detalleMem,
                          QString::fromStdString(nombrePolitica(cfg.politicaMemoria)));

    auto celdaDato = [](const QString& etiqueta, const QString& valor) {
        return QString("<td style='padding:6px 22px 6px 0;'><span style='color:#8A94A6; font-size:11px;'>%1</span>"
                       "<br><span style='font-size:16px;'>%2</span></td>")
            .arg(etiqueta, valor);
    };
    QString html = "<table cellspacing='0'><tr>";
    if (metricaElegida_ == 0) {
        html += celdaDato("Uso (últimos 5 t)", porcentaje(s.pctCPU));
        html += celdaDato("Utilización acumulada", util);
        html += celdaDato("Tiempo ocupado", QString("%1 de %2").arg(s.cpuOcupado).arg(t));
        html += celdaDato("Tiempo ocioso", QString::number(t - s.cpuOcupado));
        html += "</tr><tr>";
        html += celdaDato("En la CPU", enCPU);
        html += celdaDato("En cola de listos", QString::number(s.colaListos.size()));
        html += celdaDato("Procesos en el sistema", QString::number(enSistema));
        QString pol = QString::fromStdString(nombrePoliticaCPU(cfg.politicaCPU));
        if (cfg.politicaCPU == PoliticaCPU::RoundRobin) {
            pol += QString(" (q = %1)").arg(cfg.quantum);
        }
        html += celdaDato("Planificación", pol);
    } else {
        html += celdaDato("En uso (U)", QString("%1 KB").arg(s.U));
        html += celdaDato("Libre (L)", QString("%1 KB").arg(s.L));
        html += celdaDato("Frag. interna", QString("%1 KB").arg(s.FI));
        html += celdaDato("Frag. externa", QString("%1 KB").arg(s.FE));
        html += "</tr><tr>";
        html += celdaDato("Huecos k", QString::number(s.huecos));
        html += celdaDato("Mayor hueco", QString("%1 KB").arg(s.mayorHueco));
        html += celdaDato("Esperando memoria", QString::number(s.colaMemoria.size()));
        QString tipo = (cfg.tipo == TipoParticion::Fija) ? "Fijas" : "Dinámicas";
        html +=
            celdaDato("Particiones", tipo + " · " + QString::fromStdString(nombrePolitica(cfg.politicaMemoria)));
    }
    html += "</tr></table>";
    lbDetalleRend_->setText(html);
}

// =====================================================================
//                          SIMULACIÓN
// =====================================================================
void VentanaPrincipal::simular() {
    detenerReproduccion();
    animacion_->stop();

    ConfigSimulacion cfg;
    std::vector<Proceso> ps;
    QString error;
    if (!leerEntrada(cfg, ps, error)) {
        QMessageBox::warning(this, "Datos incompletos", error);
        irAPagina(PagConfig);
        return;
    }
    std::string err;
    if (!sim_.ejecutar(cfg, ps, &err)) {
        QMessageBox::warning(this, "No se pudo simular", QString::fromStdString(err));
        irAPagina(PagConfig);
        return;
    }

    // Misma entrada con las cuatro políticas de memoria, para la comparación
    for (int k = 0; k < NUM_POLITICAS; ++k) {
        ConfigSimulacion c = cfg;
        c.politicaMemoria = static_cast<Politica>(k);
        comparacion_[k].ejecutar(c, ps);
    }
    haySimulacion_ = true;

    QString cuanto =
        (cfg.politicaCPU == PoliticaCPU::RoundRobin) ? QString(" (q = %1)").arg(cfg.quantum) : QString();
    QString particion = (cfg.tipo == TipoParticion::Fija) ? "Particiones fijas" : "Particiones dinámicas";
    QString resumen = QString("%1 · %2 · %3%4 · S = %5 KB")
                          .arg(particion)
                          .arg(QString::fromStdString(nombrePolitica(cfg.politicaMemoria)))
                          .arg(QString::fromStdString(nombrePoliticaCPU(cfg.politicaCPU)))
                          .arg(cuanto)
                          .arg(sim_.instantes().front().S);
    bandaSim_->setSubtitulo(resumen);
    bandaRes_->setSubtitulo(resumen);

    // Los gráficos empiezan de cero con la nueva simulación
    wMemoria_->reiniciar();
    wEvolucion_->setDatos(&sim_.instantes());
    wGantt_->setDatos(&sim_.instantes(), &sim_.procesos());
    wEstados_->setDatos(&sim_.instantes(), &sim_.procesos());
    scEstados_->setFixedHeight(wEstados_->minimumHeight() + 14);
    for (int k = 0; k < 4; ++k) {
        kpiDesde_[k] = 0;
        kpiHasta_[k] = 0;
        kpiVisible_[k] = 0;
    }

    tablaEstado_->setRowCount((int)sim_.procesos().size());
    ajustarAlto(tablaEstado_);

    // Series del administrador de procesos (una por instante)
    serieCPU_.clear();
    serieMemoria_.clear();
    for (const Instantanea& in : sim_.instantes()) {
        serieCPU_.push_back(in.pctCPU);
        serieMemoria_.push_back(in.pct(in.U));
    }
    tablaAdm_->setSortingEnabled(false);
    tablaAdm_->setRowCount((int)sim_.procesos().size());
    seleccionarMetrica(metricaElegida_);

    slider_->blockSignals(true);
    slider_->setRange(0, (int)sim_.instantes().size() - 1);
    slider_->setValue(0);
    slider_->blockSignals(false);
    mostrarInstante(0);
    actualizarResultados();
    irAPagina(PagSimulacion);
}

// Duración de la transición: más corta que el paso de la reproducción
int VentanaPrincipal::duracionAnimacion() const {
    const int pasos[] = {1400, 700, 350, 175};
    int paso = pasos[cbVelocidad_->currentIndex()];
    int duracion = (int)(paso * 0.8);
    return std::clamp(duracion, 140, 650);
}

// Se llama muchas veces por segundo mientras dura la transición (p va de 0 a 1)
void VentanaPrincipal::aplicarProgreso(double p) {
    wMemoria_->setProgreso(p);
    wDona_->setProgreso(p);
    wEvolucion_->setProgreso(p);
    wGantt_->setProgreso(p);
    wRendimiento_->setProgreso(p);
    wEstados_->setProgreso(p);
    pintarKPIs(p);
}

void VentanaPrincipal::pintarKPIs(double p) {
    if (!haySimulacion_) {
        return;
    }
    const Instantanea& s = sim_.instantes()[tVisible_];
    for (int k = 0; k < 4; ++k) {
        kpiVisible_[k] = kpiDesde_[k] + (kpiHasta_[k] - kpiDesde_[k]) * p;
    }
    auto kb = [](double v) {
        return QString("%1 KB").arg((int)std::lround(v));
    };
    auto pct = [&s](double v) {
        return porcentaje(s.S > 0 ? 100.0 * v / s.S : 0.0);
    };
    kpiU_->setValor(kb(kpiVisible_[0]), pct(kpiVisible_[0]), QString("de S = %1 KB").arg(s.S));
    kpiFI_->setValor(kb(kpiVisible_[1]), pct(kpiVisible_[1]), "Σ (s − m) dentro de bloques");
    QString detalleFE = (s.FE > 0) ? "L ≥ m, pero C = ∅" : "nadie bloqueado por huecos";
    kpiFE_->setValor(kb(kpiVisible_[2]), pct(kpiVisible_[2]), detalleFE);
    QString detalleL = QString("k = %1 · máx. hueco %2").arg(s.huecos).arg(s.mayorHueco);
    kpiL_->setValor(kb(kpiVisible_[3]), pct(kpiVisible_[3]), detalleL);
}

void VentanaPrincipal::mostrarInstante(int t) {
    if (!haySimulacion_ || t < 0 || t >= (int)sim_.instantes().size()) {
        return;
    }
    const Instantanea& s = sim_.instantes()[t];
    const auto& ps = sim_.procesos();
    const int ultimo = (int)sim_.instantes().size() - 1;
    tVisible_ = t;

    // Banda
    lbBandaT_->setText(QString("%1 / %2").arg(t).arg(ultimo));
    lbBandaK_->setText(QString::number(s.huecos));
    lbBandaIFE_->setText(QString::number(s.IFE, 'f', 2));

    // KPIs: la transición parte de lo que se ve ahora
    for (int k = 0; k < 4; ++k) {
        kpiDesde_[k] = kpiVisible_[k];
    }
    kpiHasta_[0] = s.U;
    kpiHasta_[1] = s.FI;
    kpiHasta_[2] = s.FE;
    kpiHasta_[3] = s.L;

    // Chips
    chipT_->setText(QString("t = %1").arg(t));
    chipConservacion_->setObjectName(s.conservacionOK ? "chipOk" : "chipMal");
    QString marca = s.conservacionOK ? "✓" : "✗";
    chipConservacion_->setText(
        QString("S = U + FI + L  →  %1 = %2 + %3 + %4  %5").arg(s.S).arg(s.U).arg(s.FI).arg(s.L).arg(marca));
    chipConservacion_->style()->unpolish(chipConservacion_);
    chipConservacion_->style()->polish(chipConservacion_);
    if (s.L == 0) {
        chipFE_->setText("IFE = 0 (no hay memoria libre)");
    } else {
        chipFE_->setText(QString("IFE = 1 − %1 / %2 = %3").arg(s.mayorHueco).arg(s.L).arg(s.IFE, 0, 'f', 2));
    }

    // Gráficos: reciben el instante nuevo y quedan listos para la transición
    wMemoria_->mostrar(&s, &ps, sim_.config().tipo);
    wDona_->mostrar(&s);
    wEvolucion_->setInstante(t);
    wGantt_->setInstante(t);
    wEstados_->setInstante(t);
    wRendimiento_->setInstante(t);

    // Uso de CPU acumulado hasta t (resumen del Gantt)
    if (t > 0) {
        chipGantt_->setText(
            QString("CPU ocupada %1 / %2 → %3").arg(s.cpuOcupado).arg(t).arg(porcentaje(s.pctCPUAcumulado)));
    } else {
        chipGantt_->setText("CPU ocupada 0 / 0");
    }
    actualizarAdministrador(t);

    animacion_->stop();
    if (chkAnimar_->isChecked()) {
        animacion_->setDuration(duracionAnimacion());
        animacion_->start();
    } else {
        aplicarProgreso(1.0);
    }

    // Tabla de procesos en t
    for (int j = 0; j < (int)ps.size(); ++j) {
        const Proceso& p = ps[j];
        auto* nom = celda(QString::fromStdString(p.nombre), false);
        nom->setData(DelegadoProceso::RolPid, j + 1);
        tablaEstado_->setItem(j, 0, nom);
        tablaEstado_->setItem(j, 1, celda(QString::number(p.tamanio)));
        tablaEstado_->setItem(j, 2, celda(QString::number(p.llegada)));
        tablaEstado_->setItem(j, 3, celda(QString::number(p.rafaga)));
        tablaEstado_->setItem(j, 4, celda(QString::number(s.restantes[j])));
        auto* est = celda("", false);
        est->setData(DelegadoEstado::RolEstado, static_cast<int>(s.estados[j]));
        tablaEstado_->setItem(j, 5, est);
        QString bloque = "—";
        QString fi = "—";
        for (const Bloque& b : s.bloques) {
            if (b.pid == p.pid) {
                bloque = QString("[%1, %2)").arg(b.inicio).arg(b.fin());
                fi = QString("%1 KB").arg(b.fragInterna());
            }
        }
        tablaEstado_->setItem(j, 6, celda(bloque));
        tablaEstado_->setItem(j, 7, celda(fi));
    }

    // Colas
    auto chips = [&](const std::vector<int>& idxs) {
        if (idxs.empty()) {
            return QString("<span style='color:#A3ACBA'>vacía</span>");
        }
        QString html;
        for (int idx : idxs) {
            QString color = Tema::colorProceso(idx + 1).name();
            html +=
                QString("<span style='background:%1; color:white; font-weight:bold;'>&nbsp;%2&nbsp;</span>&nbsp; ")
                    .arg(color)
                    .arg(nombreDe(ps, idx));
        }
        return html;
    };
    if (s.enCPU >= 0) {
        lbCPU_->setText(chips({s.enCPU}));
    } else {
        lbCPU_->setText("<span style='color:#A3ACBA'>ociosa</span>");
    }
    lbColaListos_->setText(chips(s.colaListos));
    lbColaMem_->setText(chips(s.colaMemoria));

    // Bitácora: eventos hasta t (instantes más recientes arriba; dentro de un mismo t, en orden)
    bitacora_->clear();
    std::vector<const Evento*> visibles;
    for (const Evento& e : sim_.eventos()) {
        if (e.t <= t) {
            visibles.push_back(&e);
        }
    }
    std::stable_sort(visibles.begin(), visibles.end(),
                     [](const Evento* a, const Evento* b) { return a->t > b->t; });
    for (const Evento* ev : visibles) {
        QColor c = Tema::textoSuave;
        switch (ev->tipo) {
        case TipoEvento::Llegada:
            c = Tema::textoSuave;
            break;
        case TipoEvento::Asignacion:
            c = Tema::cian;
            break;
        case TipoEvento::Espera:
            c = Tema::ambar;
            break;
        case TipoEvento::CPU:
            c = Tema::verde;
            break;
        case TipoEvento::Fin:
            c = Tema::coral;
            break;
        case TipoEvento::Rechazo:
            c = Tema::rojo;
            break;
        }
        QString texto = QString("t = %1   %2").arg(ev->t).arg(QString::fromStdString(ev->texto));
        auto* item = new QListWidgetItem(Iconos::punto(c), texto);
        if (ev->t == t) {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
        } else {
            item->setForeground(Tema::textoSuave);
        }
        bitacora_->addItem(item);
    }
}

void VentanaPrincipal::alternarReproduccion() {
    if (temporizador_->isActive()) {
        detenerReproduccion();
        return;
    }
    if (slider_->value() >= slider_->maximum()) {
        slider_->setValue(0);
    }
    const int ms[] = {1400, 700, 350, 175};
    temporizador_->start(ms[cbVelocidad_->currentIndex()]);
    btnPlay_->setText("  Pausa");
    btnPlay_->setIcon(Iconos::crear("pausa", Qt::white, 12));
}

void VentanaPrincipal::detenerReproduccion() {
    if (temporizador_ == nullptr) {
        return;
    }
    temporizador_->stop();
    btnPlay_->setText("  Reproducir");
    btnPlay_->setIcon(Iconos::crear("play", Qt::white, 12));
}

void VentanaPrincipal::avanzarAutomatico() {
    if (slider_->value() >= slider_->maximum()) {
        detenerReproduccion();
        return;
    }
    slider_->setValue(slider_->value() + 1);
}

// =====================================================================
//                     GENERADOR Y EXPORTACIÓN
// =====================================================================
void VentanaPrincipal::generarAleatorio() {
    // El proceso más grande no debe superar lo que cabe en la memoria configurada
    int limite = spS_->value();
    if (cbTipo_->currentIndex() == 1) {
        limite = 0;
        const QStringList partes =
            edParticiones_->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
        for (const QString& parte : partes) {
            limite = std::max(limite, parte.toInt());
        }
    }
    int maxBloques = std::max(1, std::min(limite, 450) / 50);

    auto* azar = QRandomGenerator::global();
    tablaEntrada_->setRowCount(0);
    int llegada = 0;
    for (int i = 1; i <= 7; ++i) {
        int m = 50 * (1 + azar->bounded(maxBloques));
        if (i > 1) {
            llegada += azar->bounded(3);
        }
        int r = 1 + azar->bounded(6);
        int prioridad = 1 + azar->bounded(5);
        agregarFilaProceso(QString("P%1").arg(i), m, llegada, r, prioridad);
    }
}

void VentanaPrincipal::exportarImagen() {
    auto* sc = qobject_cast<QScrollArea*>(paginas_->currentWidget());
    if (sc == nullptr) {
        return;
    }
    const QString nombres[] = {"configuracion", "simulacion", "administrador", "resultados", "teoria"};
    QString sugerido = QString("%1_t%2.png").arg(nombres[paginas_->currentIndex()]).arg(tVisible_);
    QString ruta = QFileDialog::getSaveFileName(this, "Exportar imagen", sugerido, "Imagen PNG (*.png)");
    if (ruta.isEmpty()) {
        return;
    }
    if (!ruta.endsWith(".png", Qt::CaseInsensitive)) {
        ruta += ".png";
    }
    // Se captura la página completa, no solo la parte visible
    QWidget* contenido = sc->widget();
    QPixmap imagen = contenido->grab();
    if (imagen.save(ruta)) {
        QMessageBox::information(this, "Exportar imagen", "Imagen guardada en:\n" + ruta);
    } else {
        QMessageBox::warning(this, "Exportar imagen", "No se pudo guardar la imagen.");
    }
}

// =====================================================================
//                         RESULTADOS
// =====================================================================
void VentanaPrincipal::actualizarResultados() {
    const auto& ps = sim_.procesos();
    const Resumen r = sim_.resumen();

    kpiT_->setValor(QString::number(r.retornoMedio, 'f', 2), QString("%1 terminados").arg(r.terminados),
                    "u. de tiempo");
    kpiW_->setValor(QString::number(r.esperaMedia, 'f', 2), QString("%1 rechazados").arg(r.rechazados),
                    "memoria + CPU");
    kpiR_->setValor(QString::number(r.respuestaMedia, 'f', 2), "promedio", "hasta la 1ª CPU");
    kpiCPUuso_->setValor(porcentaje(r.usoCPU), QString("%1 / %2").arg(r.cpuOcupada).arg(r.tiempoTotal),
                         QString("%1 t ociosa").arg(r.cpuOciosa));
    kpiFEm_->setValor(porcentaje(r.feMedio), QString("%1 instantes").arg(r.instantesConFE), "con FE > 0");

    // ---- Tabla por proceso ----
    const int ESTADO = 11;
    tablaResultados_->setRowCount((int)ps.size() + 1);
    auto tiempo = [](int v) {
        return (v < 0) ? QString("—") : QString::number(v);
    };
    for (int j = 0; j < (int)ps.size(); ++j) {
        const Proceso& p = ps[j];
        bool termino = (p.estado == Estado::Terminado);
        auto* nom = celda(QString::fromStdString(p.nombre), false);
        nom->setData(DelegadoProceso::RolPid, j + 1);
        tablaResultados_->setItem(j, 0, nom);
        tablaResultados_->setItem(j, 1, celda(QString::number(p.tamanio)));
        tablaResultados_->setItem(j, 2, celda(QString::number(p.llegada)));
        tablaResultados_->setItem(j, 3, celda(QString::number(p.rafaga)));
        tablaResultados_->setItem(j, 4, celda(QString::number(p.prioridad)));
        tablaResultados_->setItem(j, 5, celda(tiempo(p.tCarga)));
        tablaResultados_->setItem(j, 6, celda(tiempo(p.tPrimeraCPU)));
        tablaResultados_->setItem(j, 7, celda(tiempo(p.tFin)));
        tablaResultados_->setItem(j, 8, celda(termino ? QString::number(p.retorno()) : "—"));
        tablaResultados_->setItem(j, 9, celda(termino ? QString::number(p.espera()) : "—"));
        tablaResultados_->setItem(j, 10, celda(termino ? QString::number(p.respuesta()) : "—"));
        auto* est = celda("", false);
        est->setData(DelegadoEstado::RolEstado, static_cast<int>(p.estado));
        tablaResultados_->setItem(j, ESTADO, est);
    }
    int ult = (int)ps.size();
    tablaResultados_->setItem(ult, 0, celda("Promedio"));
    for (int c = 1; c <= 7; ++c) {
        tablaResultados_->setItem(ult, c, celda(""));
    }
    tablaResultados_->setItem(ult, 8, celda(QString::number(r.retornoMedio, 'f', 2)));
    tablaResultados_->setItem(ult, 9, celda(QString::number(r.esperaMedia, 'f', 2)));
    tablaResultados_->setItem(ult, 10, celda(QString::number(r.respuestaMedia, 'f', 2)));
    tablaResultados_->setItem(ult, ESTADO, celda(""));
    for (int c = 0; c < tablaResultados_->columnCount(); ++c) {
        QTableWidgetItem* it = tablaResultados_->item(ult, c);
        QFont f = it->font();
        f.setBold(true);
        it->setFont(f);
        it->setBackground(QColor(0xF7, 0xF8, 0xFB));
    }
    ajustarAlto(tablaResultados_);

    // ---- Comparación de las 4 políticas ----
    Resumen rc[NUM_POLITICAS];
    for (int k = 0; k < NUM_POLITICAS; ++k) {
        rc[k] = comparacion_[k].resumen();
    }
    tablaComparacion_->setRowCount(NUM_POLITICAS);
    for (int k = 0; k < NUM_POLITICAS; ++k) {
        const Resumen& x = rc[k];
        auto* nom = celda(QString::fromStdString(nombrePolitica(static_cast<Politica>(k))));
        if (k == static_cast<int>(sim_.config().politicaMemoria)) {
            nom->setText(nom->text() + "  (actual)");
            QFont f = nom->font();
            f.setBold(true);
            nom->setFont(f);
        }
        tablaComparacion_->setItem(k, 0, nom);
        tablaComparacion_->setItem(k, 1, celda(porcentaje(x.usadoMedio)));
        tablaComparacion_->setItem(k, 2, celda(porcentaje(x.fiMedio)));
        tablaComparacion_->setItem(k, 3, celda(porcentaje(x.feMedio)));
        tablaComparacion_->setItem(k, 4, celda(porcentaje(x.feMaximo)));
        tablaComparacion_->setItem(k, 5, celda(QString::number(x.instantesConFE)));
        tablaComparacion_->setItem(k, 6, celda(QString::number(x.retornoMedio, 'f', 2)));
        tablaComparacion_->setItem(k, 7, celda(QString::number(x.esperaMedia, 'f', 2)));
        tablaComparacion_->setItem(k, 8, celda(porcentaje(x.usoCPU)));
        tablaComparacion_->setItem(k, 9, celda(QString::number(x.tiempoTotal)));
    }

    // Resalta en verde el mejor valor de la columna (todos, si hay empate).
    // Devuelve el índice ganador, o -1 si todas las políticas empatan.
    auto marcarMejor = [&](int col, auto valor, bool menorEsMejor) {
        int mejor = 0;
        for (int k = 1; k < NUM_POLITICAS; ++k) {
            bool gana = menorEsMejor ? valor(rc[k]) < valor(rc[mejor]) : valor(rc[k]) > valor(rc[mejor]);
            if (gana) {
                mejor = k;
            }
        }
        int empates = 0;
        for (int k = 0; k < NUM_POLITICAS; ++k) {
            if (std::abs(valor(rc[k]) - valor(rc[mejor])) > 1e-9) {
                continue;
            }
            ++empates;
            QTableWidgetItem* it = tablaComparacion_->item(k, col);
            QFont f = it->font();
            f.setBold(true);
            it->setFont(f);
            it->setForeground(QColor(0x01, 0x98, 0x6D));
        }
        return (empates == NUM_POLITICAS) ? -1 : mejor;
    };
    marcarMejor(1, [](const Resumen& x) { return x.usadoMedio; }, false);
    marcarMejor(2, [](const Resumen& x) { return x.fiMedio; }, true);
    int mejorFE = marcarMejor(3, [](const Resumen& x) { return x.feMedio; }, true);
    marcarMejor(4, [](const Resumen& x) { return x.feMaximo; }, true);
    marcarMejor(5, [](const Resumen& x) { return (double)x.instantesConFE; }, true);
    marcarMejor(6, [](const Resumen& x) { return x.retornoMedio; }, true);
    int mejorW = marcarMejor(7, [](const Resumen& x) { return x.esperaMedia; }, true);
    marcarMejor(8, [](const Resumen& x) { return x.usoCPU; }, false);
    marcarMejor(9, [](const Resumen& x) { return (double)x.tiempoTotal; }, true);
    ajustarAlto(tablaComparacion_);

    auto nomPol = [](int k) {
        return QString::fromStdString(nombrePolitica(static_cast<Politica>(k)));
    };
    QString fe;
    if (mejorFE < 0) {
        fe = QString("todas las políticas tuvieron la misma fragmentación externa media (%1)")
                 .arg(porcentaje(rc[0].feMedio));
    } else {
        fe = QString("<b>%1</b> tuvo la menor fragmentación externa media (%2)")
                 .arg(nomPol(mejorFE))
                 .arg(porcentaje(rc[mejorFE].feMedio));
    }
    QString w;
    if (mejorW < 0) {
        w = QString("la espera media fue igual en todas (%1)").arg(QString::number(rc[0].esperaMedia, 'f', 2));
    } else {
        w = QString("<b>%1</b> logró la menor espera media (%2)")
                .arg(nomPol(mejorW))
                .arg(QString::number(rc[mejorW].esperaMedia, 'f', 2));
    }
    lbConclusion_->setText(QString("<b>Lectura:</b> con esta entrada, %1, y %2. En verde, el mejor valor de "
                                   "cada columna. La conclusión depende de los datos: pruebe otras cargas.")
                               .arg(fe, w));

    std::vector<double> fi;
    std::vector<double> feMedia;
    std::vector<double> usado;
    for (int k = 0; k < NUM_POLITICAS; ++k) {
        fi.push_back(rc[k].fiMedio);
        feMedia.push_back(rc[k].feMedio);
        usado.push_back(rc[k].usadoMedio);
    }
    std::vector<WidgetBarras::Serie> series = {
        {"% Frag. interna", Tema::coral, fi},
        {"% Frag. externa", Tema::ambar, feMedia},
        {"% Usado", Tema::cian, usado},
    };
    wBarras_->setDatos({"Primer", "Mejor", "Peor", "Siguiente"}, series, "%");
}
