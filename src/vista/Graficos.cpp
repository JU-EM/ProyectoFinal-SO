#include "Graficos.h"
#include "Tema.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

// ---------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------
static QString kb(int v) {
    return QString("%1 KB").arg(v);
}

// Interpolación lineal: a cuando p = 0, b cuando p = 1
static double mezclar(double a, double b, double p) {
    return a + (b - a) * p;
}

static QColor conAlfa(QColor c, double alfa) {
    c.setAlphaF(std::clamp(alfa, 0.0, 1.0) * c.alphaF());
    return c;
}

static void dibujarLeyenda(QPainter& p, qreal x, qreal y, const QColor& c, const QString& texto,
                           bool rayado = false, bool punteado = false) {
    QRectF cuadro(x, y - 6, 12, 12);
    if (punteado) {
        p.setPen(QPen(c.darker(130), 1, Qt::DashLine));
    } else {
        p.setPen(Qt::NoPen);
    }
    p.setBrush(c);
    if (rayado) {
        p.setBrush(QBrush(Tema::coral, Qt::BDiagPattern));
    }
    p.drawRoundedRect(cuadro, 2, 2);
    p.setPen(Tema::textoSuave);
    p.drawText(QPointF(x + 18, y + 4), texto);
}

// =====================================================================
//                          MAPA DE MEMORIA
// =====================================================================
WidgetMemoria::WidgetMemoria(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(215);
    setMouseTracking(true);
}

void WidgetMemoria::reiniciar() {
    anterior_ = nullptr;
    actual_ = nullptr;
    progreso_ = 1.0;
    update();
}

void WidgetMemoria::mostrar(const Instantanea* s, const std::vector<Proceso>* ps, TipoParticion tipo) {
    anterior_ = actual_;
    actual_ = s;
    ps_ = ps;
    tipo_ = tipo;
    progreso_ = (anterior_ == nullptr) ? 1.0 : 0.0;
    update();
}

void WidgetMemoria::setProgreso(double p) {
    progreso_ = p;
    update();
}

QRectF WidgetMemoria::areaBarra() const {
    return QRectF(10, 40, width() - 20, 86);
}

// Escala horizontal: x = izquierda + (d / S) · ancho
qreal WidgetMemoria::xDeDireccion(double direccion) const {
    QRectF a = areaBarra();
    return a.left() + a.width() * direccion / actual_->S;
}

QRectF WidgetMemoria::rectBloque(const Bloque& b) const {
    QRectF a = areaBarra();
    qreal x0 = xDeDireccion(b.inicio);
    qreal x1 = xDeDireccion(b.fin());
    return QRectF(x0, a.top(), x1 - x0, a.height());
}

const Bloque* WidgetMemoria::bloqueDe(const Instantanea* s, int pid) const {
    if (s == nullptr) {
        return nullptr;
    }
    for (const Bloque& b : s->bloques) {
        if (b.pid == pid) {
            return &b;
        }
    }
    return nullptr;
}

QString WidgetMemoria::nombreProceso(int pid) const {
    int idx = pid - 1;
    if (ps_ != nullptr && idx >= 0 && idx < (int)ps_->size()) {
        return QString::fromStdString((*ps_)[idx].nombre);
    }
    return QString("P%1").arg(pid);
}

void WidgetMemoria::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (actual_ == nullptr || actual_->S <= 0) {
        p.setPen(Tema::textoSuave);
        p.drawText(rect(), Qt::AlignCenter, "Ejecute una simulación para ver la memoria");
        return;
    }
    const QRectF a = areaBarra();
    const QFont base = font();
    const double t = progreso_;
    const bool hayAnterior = (anterior_ != nullptr && anterior_->S == actual_->S);

    // 1) Fondo: toda la barra es "libre" salvo lo que se pinte encima
    p.setPen(Qt::NoPen);
    p.setBrush(Tema::libre);
    p.drawRoundedRect(a, 4, 4);

    // 2) Huecos libres: los anteriores se desvanecen y los nuevos aparecen.
    //    Si un hueco no cambió, se dibuja siempre con opacidad completa.
    auto dibujarHueco = [&](const Bloque& b, double alfa, bool fe, bool conTexto) {
        QRectF r = rectBloque(b);
        QColor relleno = fe ? QColor(0xFF, 0xF6, 0xE6) : Tema::libre;
        QColor bordeHueco = fe ? Tema::ambar : QColor(0xC3, 0xCA, 0xD5);
        p.setBrush(conAlfa(relleno, alfa));
        p.setPen(QPen(conAlfa(bordeHueco, alfa), 1.4, Qt::DashLine));
        p.drawRect(r.adjusted(1, 1, -1, -1));
        if (conTexto && r.width() > 34) {
            QFont f = base;
            f.setPointSizeF(8);
            p.setFont(f);
            QColor colorTexto = fe ? Tema::ambar.darker(125) : Tema::textoSuave;
            p.setPen(conAlfa(colorTexto, alfa));
            QString texto = fe ? "Libre (FE)\n%1" : "Libre\n%1";
            p.drawText(r, Qt::AlignCenter, texto.arg(kb(b.tamanio)));
        }
    };
    auto mismoHuecoEn = [](const Instantanea* s, const Bloque& b) {
        for (const Bloque& o : s->bloques) {
            if (o.estaLibre() && o.inicio == b.inicio && o.tamanio == b.tamanio) {
                return true;
            }
        }
        return false;
    };
    if (hayAnterior) {
        for (const Bloque& b : anterior_->bloques) {
            if (b.estaLibre() && !mismoHuecoEn(actual_, b)) {
                dibujarHueco(b, 1.0 - t, anterior_->FE > 0, false);
            }
        }
    }
    for (const Bloque& b : actual_->bloques) {
        if (!b.estaLibre()) {
            continue;
        }
        bool igual = hayAnterior && mismoHuecoEn(anterior_, b);
        double alfa = igual ? 1.0 : t;
        dibujarHueco(b, alfa, actual_->FE > 0, true);
    }

    // 3) Bloques ocupados: se interpolan entre el instante anterior y el nuevo
    //    - el proceso sigue: se mueve/cambia de tamaño suavemente
    //    - el proceso llega: su bloque se "llena" de izquierda a derecha
    //    - el proceso sale: su bloque se "vacía" y se desvanece
    std::set<int> pids;
    for (const Bloque& b : actual_->bloques) {
        if (!b.estaLibre()) {
            pids.insert(b.pid);
        }
    }
    if (hayAnterior) {
        for (const Bloque& b : anterior_->bloques) {
            if (!b.estaLibre()) {
                pids.insert(b.pid);
            }
        }
    }

    for (int pid : pids) {
        const Bloque* antes = hayAnterior ? bloqueDe(anterior_, pid) : nullptr;
        const Bloque* ahora = bloqueDe(actual_, pid);

        double inicio = 0;
        double tamanio = 0;
        double usado = 0;      // lo que se ve lleno ahora (crece o se vacía)
        double usadoReal = 0;  // m_j: dónde empieza la fragmentación interna
        double alfa = 1.0;
        if (antes != nullptr && ahora != nullptr) {
            inicio = mezclar(antes->inicio, ahora->inicio, t);
            tamanio = mezclar(antes->tamanio, ahora->tamanio, t);
            usado = mezclar(antes->tamUsado, ahora->tamUsado, t);
            usadoReal = usado;
        } else if (ahora != nullptr) {
            inicio = ahora->inicio;
            tamanio = ahora->tamanio;
            usado = ahora->tamUsado * t;
            usadoReal = ahora->tamUsado;
            alfa = std::min(1.0, 0.25 + t);
        } else {
            inicio = antes->inicio;
            tamanio = antes->tamanio;
            usado = antes->tamUsado * (1.0 - t);
            usadoReal = antes->tamUsado;
            alfa = 1.0 - t;
        }

        qreal x0 = xDeDireccion(inicio);
        qreal x1 = xDeDireccion(inicio + tamanio);
        qreal xu = xDeDireccion(inicio + usado);
        qreal xr = xDeDireccion(inicio + usadoReal);
        QRectF bloque(x0, a.top(), x1 - x0, a.height());
        QRectF parteUsada(x0, a.top(), xu - x0, a.height());
        QRectF parteFI(xr, a.top(), x1 - xr, a.height());

        // Fragmentación interna: s - m (rayado coral), solo si el bloque es mayor que el proceso
        bool hayFI = (ahora != nullptr && ahora->fragInterna() > 0) ||
                     (ahora == nullptr && antes != nullptr && antes->fragInterna() > 0);
        if (hayFI && parteFI.width() > 0.5) {
            // La FI aparece (o desaparece) con la transición, siempre en su lugar real
            double alfaFI = alfa;
            if (antes == nullptr) {
                alfaFI = t;
            }
            p.setPen(Qt::NoPen);
            p.setBrush(conAlfa(Tema::coralSuave, alfaFI));
            p.drawRect(parteFI);
            p.setBrush(QBrush(conAlfa(Tema::coral, alfaFI), Qt::BDiagPattern));
            p.drawRect(parteFI);
            int fi = (ahora != nullptr) ? ahora->fragInterna() : antes->fragInterna();
            if (parteFI.width() > 30 && ahora != nullptr) {
                QFont f = base;
                f.setPointSizeF(7.5);
                f.setBold(true);
                p.setFont(f);
                p.setPen(conAlfa(Tema::coralOscuro, alfaFI));
                QRectF etiqueta(parteFI.left(), parteFI.bottom() - 18, parteFI.width(), 16);
                p.drawText(etiqueta, Qt::AlignCenter, QString("FI %1").arg(fi));
            }
        }

        // Parte usada por el proceso: m_j
        p.setPen(Qt::NoPen);
        p.setBrush(conAlfa(Tema::colorProceso(pid), alfa));
        p.drawRect(parteUsada);

        // Nombre del proceso y tamaño
        if (parteUsada.width() > 26) {
            QFont f = base;
            f.setBold(true);
            f.setPointSizeF(parteUsada.width() > 50 ? 10 : 8);
            p.setFont(f);
            p.setPen(conAlfa(Qt::white, alfa));
            p.drawText(parteUsada.adjusted(0, -10, 0, -10), Qt::AlignCenter, nombreProceso(pid));
            QFont f2 = base;
            f2.setPointSizeF(7.5);
            p.setFont(f2);
            const Bloque* ref = (ahora != nullptr) ? ahora : antes;
            p.drawText(parteUsada.adjusted(0, 14, 0, 14), Qt::AlignCenter, kb(ref->tamUsado));
        }

        // Línea blanca entre bloques en dinámicas
        if (tipo_ == TipoParticion::Dinamica && inicio > 0) {
            p.setPen(QPen(conAlfa(Qt::white, alfa), 1.5));
            p.drawLine(QPointF(x0, a.top()), QPointF(x0, a.bottom()));
        }

        // Marca de CPU sobre el proceso en ejecución
        if (ahora != nullptr && actual_->enCPU == pid - 1) {
            QRectF chip(bloque.left() + 4, a.top() - 24, 46, 18);
            p.setPen(Qt::NoPen);
            p.setBrush(conAlfa(Tema::verde, std::min(1.0, 0.3 + t)));
            p.drawRoundedRect(chip, 9, 9);
            QFont f = base;
            f.setPointSizeF(7.5);
            f.setBold(true);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(chip, Qt::AlignCenter, "CPU");
            p.setPen(QPen(conAlfa(Tema::verde, std::min(1.0, 0.3 + t)), 2.5));
            p.setBrush(Qt::NoBrush);
            p.drawRect(bloque.adjusted(1.2, 1.2, -1.2, -1.2));
        }
    }

    // 4) Límites de partición en fijas (no cambian nunca)
    if (tipo_ == TipoParticion::Fija) {
        p.setPen(QPen(Tema::oscuro, 2.2));
        for (const Bloque& b : actual_->bloques) {
            if (b.inicio > 0) {
                qreal x = xDeDireccion(b.inicio);
                p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
            }
        }
    }
    p.setPen(QPen(Tema::borde, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(a, 4, 4);

    // 5) Eje de direcciones (d_i) debajo de la barra
    QFont fe = base;
    fe.setPointSizeF(7.5);
    p.setFont(fe);
    QFontMetrics fm(fe);
    qreal ultimoX = -1000;
    auto marca = [&](int dir) {
        qreal x = xDeDireccion(dir);
        p.setPen(QPen(Tema::textoSuave, 1));
        p.drawLine(QPointF(x, a.bottom() + 2), QPointF(x, a.bottom() + 6));
        QString texto = QString::number(dir);
        qreal w = fm.horizontalAdvance(texto);
        qreal tx = std::clamp(x - w / 2, a.left(), a.right() - w);
        if (tx - ultimoX > 6) {
            p.drawText(QPointF(tx, a.bottom() + 17), texto);
            ultimoX = tx + w;
        }
    };
    for (const Bloque& b : actual_->bloques) {
        marca(b.inicio);
    }
    marca(actual_->S);

    // 6) Puntero de Siguiente Ajuste (dónde empieza la próxima búsqueda)
    if (actual_->punteroNF >= 0) {
        double dir = actual_->punteroNF;
        if (hayAnterior && anterior_->punteroNF >= 0) {
            dir = mezclar(anterior_->punteroNF, actual_->punteroNF, t);
        }
        qreal x = xDeDireccion(dir);
        qreal y0 = a.bottom() + 22;
        QPolygonF flecha;
        flecha << QPointF(x - 6, y0 + 10) << QPointF(x + 6, y0 + 10) << QPointF(x, y0);
        p.setPen(Qt::NoPen);
        p.setBrush(Tema::oscuro);
        p.drawPolygon(flecha);
        QFont f = base;
        f.setPointSizeF(7.5);
        f.setBold(true);
        p.setFont(f);
        p.setPen(Tema::oscuro);
        QString texto = QString("NF → %1").arg((int)std::lround(dir));
        qreal xTexto = std::clamp(x - 40, a.left(), a.right() - 80);
        p.drawText(QRectF(xTexto, y0 + 11, 80, 14), Qt::AlignCenter, texto);
    }

    // 7) Leyenda
    QFont fl = base;
    fl.setPointSizeF(8.5);
    p.setFont(fl);
    qreal y = height() - 12;
    qreal x = 12;
    dibujarLeyenda(p, x, y, Tema::cian, "Usado por el proceso (m)");
    x += 190;
    dibujarLeyenda(p, x, y, Tema::coralSuave, "Fragmentación interna (s − m)", true);
    x += 215;
    dibujarLeyenda(p, x, y, Tema::libre, "Libre", false, true);
    x += 70;
    dibujarLeyenda(p, x, y, QColor(0xFF, 0xF6, 0xE6), "Libre inutilizable (FE)", false, true);
    x += 180;
    if (tipo_ == TipoParticion::Fija) {
        p.setPen(QPen(Tema::oscuro, 2.2));
        p.drawLine(QPointF(x + 6, y - 7), QPointF(x + 6, y + 7));
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(x + 18, y + 4), "Límite de partición");
        x += 150;
    }
    if (actual_->punteroNF >= 0) {
        p.setPen(Qt::NoPen);
        p.setBrush(Tema::oscuro);
        QPolygonF flecha;
        flecha << QPointF(x, y + 5) << QPointF(x + 12, y + 5) << QPointF(x + 6, y - 5);
        p.drawPolygon(flecha);
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(x + 18, y + 4), "Puntero de Siguiente Ajuste");
    }
}

void WidgetMemoria::mouseMoveEvent(QMouseEvent* e) {
    if (actual_ == nullptr) {
        return;
    }
    QPointF pos = e->position();
    for (const Bloque& b : actual_->bloques) {
        if (!rectBloque(b).contains(pos)) {
            continue;
        }
        QString txt;
        if (b.estaLibre()) {
            txt = QString("<b>Hueco libre</b><br>Dirección: [%1, %2)<br>Tamaño h = %3 KB")
                      .arg(b.inicio)
                      .arg(b.fin())
                      .arg(b.tamanio);
        } else {
            txt = QString("<b>%1</b><br>Dirección: [%2, %3)<br>Bloque s = %4 KB<br>Proceso m = %5 KB"
                          "<br>Frag. interna = %6 KB")
                      .arg(nombreProceso(b.pid))
                      .arg(b.inicio)
                      .arg(b.fin())
                      .arg(b.tamanio)
                      .arg(b.tamUsado)
                      .arg(b.fragInterna());
        }
        QToolTip::showText(e->globalPosition().toPoint(), txt, this);
        return;
    }
    QToolTip::hideText();
}

// =====================================================================
//                               DONA
// =====================================================================
WidgetDona::WidgetDona(QWidget* parent) : QWidget(parent) {
    setMinimumSize(220, 215);
}

double WidgetDona::valorVisible(int k) const {
    return mezclar(desde_[k], hasta_[k], progreso_);
}

void WidgetDona::mostrar(const Instantanea* s) {
    // La transición parte de lo que se está viendo ahora mismo
    for (int k = 0; k < 3; ++k) {
        desde_[k] = valorVisible(k);
    }
    hasta_[0] = s->U;
    hasta_[1] = s->FI;
    hasta_[2] = s->L;
    if (S_ != s->S) {
        for (int k = 0; k < 3; ++k) {
            desde_[k] = hasta_[k];
        }
    }
    S_ = s->S;
    progreso_ = 0.0;
    update();
}

void WidgetDona::setProgreso(double p) {
    progreso_ = p;
    update();
}

void WidgetDona::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (S_ <= 0) {
        return;
    }
    const double U = valorVisible(0);
    const double FI = valorVisible(1);
    const double L = valorVisible(2);

    const qreal lado = std::min<qreal>(width() - 20, height() - 58);
    QRectF r((width() - lado) / 2, 4, lado, lado);
    const qreal grosor = lado * 0.13;
    QRectF anillo = r.adjusted(grosor / 2, grosor / 2, -grosor / 2, -grosor / 2);

    struct Parte {
        double valor;
        QColor color;
    };
    Parte partes[] = {{U, Tema::cian}, {FI, Tema::coral}, {L, QColor(0xE6, 0xE9, 0xF0)}};

    p.setPen(QPen(QColor(0xF1, 0xF3, 0xF7), grosor, Qt::SolidLine, Qt::FlatCap));
    p.drawArc(anillo, 0, 360 * 16);

    double inicio = 90.0;
    for (const Parte& parte : partes) {
        if (parte.valor <= 0.01) {
            continue;
        }
        double angulo = 360.0 * parte.valor / S_;
        p.setPen(QPen(parte.color, grosor, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(anillo, int(inicio * 16), int(-angulo * 16));
        inicio -= angulo;
    }

    QFont f = font();
    f.setPointSizeF(lado > 160 ? 17 : 14);
    f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(Tema::texto);
    p.drawText(r.adjusted(0, -12, 0, -12), Qt::AlignCenter, QString::number(100.0 * U / S_, 'f', 1) + "%");
    QFont f2 = font();
    f2.setPointSizeF(8.5);
    p.setFont(f2);
    p.setPen(Tema::textoSuave);
    p.drawText(r.adjusted(0, 22, 0, 22), Qt::AlignCenter, "memoria usada");

    QFont fl = font();
    fl.setPointSizeF(8.5);
    const QString etiquetas[] = {"Usado", "Frag. int.", "Libre"};
    const double valores[] = {U, FI, L};
    qreal ancho = width() / 3.0;
    for (int i = 0; i < 3; ++i) {
        qreal cx = ancho * i + ancho / 2;
        p.setFont(fl);
        p.setPen(Qt::NoPen);
        p.setBrush(partes[i].color);
        p.drawEllipse(QPointF(cx - 28, height() - 36), 4, 4);
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(cx - 22, height() - 44, 70, 16), Qt::AlignLeft | Qt::AlignVCenter, etiquetas[i]);
        QFont fb = fl;
        fb.setBold(true);
        p.setFont(fb);
        p.setPen(Tema::texto);
        int entero = (int)std::lround(valores[i]);
        QString texto = QString("%1 (%2%)").arg(entero).arg(100.0 * valores[i] / S_, 0, 'f', 1);
        p.drawText(QRectF(cx - 45, height() - 26, 90, 16), Qt::AlignCenter, texto);
    }
}

// =====================================================================
//                         EVOLUCIÓN EN EL TIEMPO
// =====================================================================
WidgetEvolucion::WidgetEvolucion(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(250);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
}

void WidgetEvolucion::setDatos(const std::vector<Instantanea>* d) {
    datos_ = d;
    tDesde_ = 0;
    tHasta_ = 0;
    progreso_ = 1.0;
    update();
}

void WidgetEvolucion::setInstante(int t) {
    tDesde_ = tiempoVisible();
    tHasta_ = t;
    progreso_ = 0.0;
    update();
}

void WidgetEvolucion::setProgreso(double p) {
    progreso_ = p;
    update();
}

double WidgetEvolucion::tiempoVisible() const {
    return mezclar(tDesde_, tHasta_, progreso_);
}

QRectF WidgetEvolucion::areaGrafico() const {
    return QRectF(44, 48, width() - 60, height() - 80);
}

int WidgetEvolucion::instanteEnX(qreal x) const {
    if (datos_ == nullptr || datos_->size() < 2) {
        return 0;
    }
    QRectF a = areaGrafico();
    int n = (int)datos_->size() - 1;
    int t = (int)std::lround((x - a.left()) / a.width() * n);
    return std::clamp(t, 0, n);
}

// Valor (en %) de una serie en un tiempo no entero: interpola entre dos instantes
double WidgetEvolucion::valorEn(double t, int campo) const {
    int n = (int)datos_->size() - 1;
    int t0 = std::clamp((int)std::floor(t), 0, n);
    int t1 = std::min(t0 + 1, n);
    auto valor = [&](int k) {
        const Instantanea& s = (*datos_)[k];
        if (campo == 0) {
            return s.pct(s.U);
        }
        if (campo == 1) {
            return s.pct(s.FI);
        }
        return s.pct(s.FE);
    };
    return mezclar(valor(t0), valor(t1), t - t0);
}

void WidgetEvolucion::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (datos_ == nullptr || datos_->empty()) {
        return;
    }
    const QRectF a = areaGrafico();
    const int n = std::max<int>(1, (int)datos_->size() - 1);
    const double tv = tiempoVisible();
    auto X = [&](double t) {
        return a.left() + a.width() * t / n;
    };
    auto Y = [&](double pct) {
        return a.bottom() - a.height() * pct / 100.0;
    };

    // Cuadrícula y eje Y (0..100 %)
    QFont f = font();
    f.setPointSizeF(8);
    p.setFont(f);
    for (int k = 0; k <= 4; ++k) {
        double v = 25.0 * k;
        p.setPen(QPen(QColor(0xEE, 0xF1, 0xF5), 1));
        p.drawLine(QPointF(a.left(), Y(v)), QPointF(a.right(), Y(v)));
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(0, Y(v) - 8, 38, 16), Qt::AlignRight | Qt::AlignVCenter, QString("%1%").arg(v));
    }
    int paso = std::max(1, n / 14);
    for (int t = 0; t <= n; t += paso) {
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(X(t) - 15, a.bottom() + 6, 30, 14), Qt::AlignCenter, QString::number(t));
    }
    p.drawText(QRectF(a.right() - 60, a.bottom() + 18, 60, 14), Qt::AlignRight, "tiempo t");

    struct Serie {
        QColor color;
        QString nombre;
        int campo;
    };
    const Serie series[] = {
        {Tema::cian, "% Usado", 0}, {Tema::coral, "% Frag. interna", 1}, {Tema::ambar, "% Frag. externa", 2}};

    auto caminos = [&](int campo, QPainterPath& linea, QPainterPath& area) {
        for (int t = 0; t <= n && t < (int)datos_->size(); ++t) {
            QPointF punto(X(t), Y(valorEn(t, campo)));
            if (t == 0) {
                linea.moveTo(punto);
                area.moveTo(X(0), a.bottom());
            }
            linea.lineTo(punto);
            area.lineTo(punto);
        }
        area.lineTo(X(n), a.bottom());
        area.closeSubpath();
    };

    // Futuro: la curva completa muy tenue (punteada)
    for (const Serie& se : series) {
        QPainterPath linea;
        QPainterPath area;
        caminos(se.campo, linea, area);
        p.setPen(QPen(conAlfa(se.color, 0.35), 1.2, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(linea);
    }

    // Pasado: hasta el tiempo visible, con relleno (se "dibuja" en vivo)
    p.save();
    p.setClipRect(QRectF(0, 0, X(tv) + 0.5, height()));
    for (const Serie& se : series) {
        QPainterPath linea;
        QPainterPath area;
        caminos(se.campo, linea, area);
        p.setPen(Qt::NoPen);
        p.setBrush(conAlfa(se.color, 0.22));
        p.drawPath(area);
        p.setPen(QPen(se.color, 2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(linea);
    }
    p.restore();

    // Marcador del instante visible
    qreal x = X(tv);
    p.setPen(QPen(Tema::oscuro, 1.2, Qt::DashLine));
    p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
    for (const Serie& se : series) {
        p.setPen(QPen(Qt::white, 2));
        p.setBrush(se.color);
        p.drawEllipse(QPointF(x, Y(valorEn(tv, se.campo))), 4.5, 4.5);
    }
    QRectF chip(std::min(x - 20, a.right() - 40), a.top() - 22, 40, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(Tema::oscuro);
    p.drawRoundedRect(chip, 9, 9);
    p.setPen(Qt::white);
    QFont fb = f;
    fb.setBold(true);
    p.setFont(fb);
    p.drawText(chip, Qt::AlignCenter, QString("t=%1").arg((int)std::lround(tv)));
    p.setFont(f);

    qreal lx = a.left();
    for (const Serie& se : series) {
        p.setPen(Qt::NoPen);
        p.setBrush(se.color);
        p.drawRoundedRect(QRectF(lx, 6, 12, 12), 2, 2);
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(lx + 17, 16), se.nombre);
        lx += 135;
    }
}

void WidgetEvolucion::mousePressEvent(QMouseEvent* e) {
    if (datos_ != nullptr && !datos_->empty()) {
        emit instanteElegido(instanteEnX(e->position().x()));
    }
}

void WidgetEvolucion::mouseMoveEvent(QMouseEvent* e) {
    if (datos_ == nullptr || datos_->empty() || !areaGrafico().contains(e->position())) {
        QToolTip::hideText();
        return;
    }
    const Instantanea& s = (*datos_)[instanteEnX(e->position().x())];
    QString txt = QString("<b>t = %1</b><br>Usado: %2%<br>Frag. interna: %3%<br>Frag. externa: %4%")
                      .arg(s.t)
                      .arg(s.pct(s.U), 0, 'f', 1)
                      .arg(s.pct(s.FI), 0, 'f', 1)
                      .arg(s.pct(s.FE), 0, 'f', 1);
    QToolTip::showText(e->globalPosition().toPoint(), txt, this);
}

// =====================================================================
//                        DIAGRAMA DE GANTT (CPU)
// =====================================================================
WidgetGantt::WidgetGantt(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(150);
    setCursor(Qt::PointingHandCursor);
}

void WidgetGantt::setDatos(const std::vector<Instantanea>* d, const std::vector<Proceso>* ps) {
    datos_ = d;
    ps_ = ps;
    tramos_.clear();
    duracion_ = 0;
    if (d != nullptr && !d->empty()) {
        // La instantánea t dice quién usa la CPU durante [t, t+1).
        // La última instantánea es el final: ya no ejecuta nada.
        duracion_ = (int)d->size() - 1;
        for (int t = 0; t < duracion_; ++t) {
            int idx = (*d)[t].enCPU;
            if (!tramos_.empty() && tramos_.back().idx == idx) {
                tramos_.back().fin = t + 1;
            } else {
                tramos_.push_back({t, t + 1, idx});
            }
        }
    }
    tDesde_ = 0;
    tHasta_ = 0;
    progreso_ = 1.0;
    update();
}

void WidgetGantt::setInstante(int t) {
    tDesde_ = tiempoVisible();
    tHasta_ = t;
    progreso_ = 0.0;
    update();
}

void WidgetGantt::setProgreso(double p) {
    progreso_ = p;
    update();
}

double WidgetGantt::tiempoVisible() const {
    return mezclar(tDesde_, tHasta_, progreso_);
}

QRectF WidgetGantt::areaBarra() const {
    return QRectF(14, 46, width() - 28, 46);
}

qreal WidgetGantt::xDeTiempo(double t) const {
    QRectF a = areaBarra();
    int n = std::max(1, duracion_);
    return a.left() + a.width() * t / n;
}

void WidgetGantt::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (datos_ == nullptr || ps_ == nullptr || duracion_ <= 0) {
        return;
    }
    const QRectF a = areaBarra();
    const double tv = tiempoVisible();
    QFont f = font();
    f.setPointSizeF(8);

    // Llegadas (flechas sobre la barra): a_j
    std::map<int, QStringList> llegadas;
    for (const Proceso& pr : *ps_) {
        llegadas[pr.llegada] << QString::fromStdString(pr.nombre);
    }
    p.setFont(f);
    for (const auto& [t, nombres] : llegadas) {
        if (t > duracion_) {
            continue;
        }
        qreal x = xDeTiempo(t);
        double alfa = (t <= tv + 0.01) ? 1.0 : 0.3;
        p.setPen(QPen(conAlfa(Tema::textoSuave, alfa), 1));
        p.drawLine(QPointF(x, a.top() - 16), QPointF(x, a.top() - 3));
        QPolygonF punta;
        punta << QPointF(x - 3, a.top() - 7) << QPointF(x + 3, a.top() - 7) << QPointF(x, a.top() - 2);
        p.setBrush(conAlfa(Tema::textoSuave, alfa));
        p.setPen(Qt::NoPen);
        p.drawPolygon(punta);
        p.setPen(conAlfa(Tema::texto, alfa));
        p.drawText(QRectF(x - 2, a.top() - 32, 150, 14), Qt::AlignLeft | Qt::AlignVCenter,
                   "↓ " + nombres.join(", "));
    }

    // Fondo de la barra (lo que todavía no ocurre)
    p.setPen(QPen(Tema::borde, 1, Qt::DashLine));
    p.setBrush(QColor(0xF7, 0xF8, 0xFB));
    p.drawRoundedRect(a, 3, 3);

    // Tramos: se revelan hasta el tiempo visible (la barra "crece" en vivo)
    QFont fb = f;
    fb.setBold(true);
    for (const Tramo& tr : tramos_) {
        double finVisible = std::min<double>(tr.fin, tv);
        if (finVisible <= tr.inicio) {
            // Aún no ocurre: se insinúa con un contorno muy tenue
            QRectF fantasma(xDeTiempo(tr.inicio), a.top(), xDeTiempo(tr.fin) - xDeTiempo(tr.inicio), a.height());
            QColor c = (tr.idx >= 0) ? Tema::colorProceso(tr.idx + 1) : Tema::textoSuave;
            p.setPen(QPen(conAlfa(c, 0.25), 1));
            p.setBrush(Qt::NoBrush);
            p.drawRect(fantasma.adjusted(1, 1, -1, -1));
            continue;
        }
        QRectF r(xDeTiempo(tr.inicio), a.top(), xDeTiempo(finVisible) - xDeTiempo(tr.inicio), a.height());
        if (tr.idx >= 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(Tema::colorProceso(tr.idx + 1));
            p.drawRect(r);
            if (r.width() > 22) {
                p.setFont(fb);
                p.setPen(Qt::white);
                p.drawText(r, Qt::AlignCenter, QString::fromStdString((*ps_)[tr.idx].nombre));
            }
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xEC, 0xEE, 0xF3));
            p.drawRect(r);
            p.setBrush(QBrush(QColor(0xC9, 0xCF, 0xD9), Qt::BDiagPattern));
            p.drawRect(r);
            if (r.width() > 40) {
                p.setFont(f);
                p.setPen(Tema::textoSuave);
                p.drawText(r, Qt::AlignCenter, "ociosa");
            }
        }
        p.setPen(QPen(Qt::white, 1.5));
        p.drawLine(QPointF(r.left(), a.top()), QPointF(r.left(), a.bottom()));
    }

    // Tiempos en los cambios de tramo (debajo de la barra)
    p.setFont(f);
    QFontMetrics fm(f);
    qreal ultimoX = -1000;
    auto tiempo = [&](int t) {
        qreal x = xDeTiempo(t);
        QString texto = QString::number(t);
        qreal w = fm.horizontalAdvance(texto);
        double alfa = (t <= tv + 0.01) ? 1.0 : 0.3;
        p.setPen(QPen(conAlfa(Tema::textoSuave, alfa), 1));
        p.drawLine(QPointF(x, a.bottom()), QPointF(x, a.bottom() + 5));
        if (x - w / 2 - ultimoX > 4) {
            p.setPen(conAlfa(Tema::texto, alfa));
            p.drawText(QPointF(x - w / 2, a.bottom() + 17), texto);
            ultimoX = x + w / 2;
        }
    };
    for (const Tramo& tr : tramos_) {
        tiempo(tr.inicio);
    }
    tiempo(duracion_);

    // Marcador del instante visible
    qreal x = xDeTiempo(std::min<double>(tv, duracion_));
    p.setPen(QPen(Tema::oscuro, 1.6));
    p.drawLine(QPointF(x, a.top() - 4), QPointF(x, a.bottom() + 4));
    p.setPen(Qt::NoPen);
    p.setBrush(Tema::oscuro);
    p.drawEllipse(QPointF(x, a.top() - 4), 3.5, 3.5);

    // Leyenda
    QFont fl = font();
    fl.setPointSizeF(8.5);
    p.setFont(fl);
    qreal ly = height() - 12;
    qreal lx = 14;
    for (int j = 0; j < (int)ps_->size(); ++j) {
        dibujarLeyenda(p, lx, ly, Tema::colorProceso(j + 1), QString::fromStdString((*ps_)[j].nombre));
        lx += 62;
    }
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xEC, 0xEE, 0xF3));
    p.drawRoundedRect(QRectF(lx, ly - 6, 12, 12), 2, 2);
    p.setPen(Tema::textoSuave);
    p.drawText(QPointF(lx + 18, ly + 4), "CPU ociosa");
    p.drawText(QRectF(lx + 110, ly - 8, width() - lx - 124, 16), Qt::AlignRight | Qt::AlignVCenter,
               "↓ = llegada del proceso (a)");
}

void WidgetGantt::mousePressEvent(QMouseEvent* e) {
    if (duracion_ <= 0) {
        return;
    }
    QRectF a = areaBarra();
    double t = (e->position().x() - a.left()) / a.width() * duracion_;
    int instante = std::clamp((int)std::floor(t), 0, duracion_);
    emit instanteElegido(instante);
}

// =====================================================================
//                       DIAGRAMA DE ESTADOS
// =====================================================================
WidgetEstados::WidgetEstados(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(120);
}

void WidgetEstados::setDatos(const std::vector<Instantanea>* d, const std::vector<Proceso>* ps) {
    datos_ = d;
    ps_ = ps;
    int filas = (ps != nullptr) ? (int)ps->size() : 0;
    int n = (d != nullptr) ? (int)d->size() : 0;
    setMinimumHeight(ALTO_CABECERA + filas * ALTO_FILA + ALTO_LEYENDA + 8);
    setMinimumWidth(ANCHO_ETIQUETA + n * 16 + 10);
    tDesde_ = 0;
    tHasta_ = 0;
    progreso_ = 1.0;
    updateGeometry();
    update();
}

void WidgetEstados::setInstante(int t) {
    tDesde_ = tiempoVisible();
    tHasta_ = t;
    progreso_ = 0.0;
    update();
}

void WidgetEstados::setProgreso(double p) {
    progreso_ = p;
    update();
}

double WidgetEstados::tiempoVisible() const {
    return mezclar(tDesde_, tHasta_, progreso_);
}

qreal WidgetEstados::anchoCelda() const {
    int n = (datos_ != nullptr) ? std::max<int>(1, (int)datos_->size()) : 1;
    return (width() - ANCHO_ETIQUETA - 10.0) / n;
}

void WidgetEstados::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (datos_ == nullptr || ps_ == nullptr || datos_->empty()) {
        return;
    }
    const qreal cw = anchoCelda();
    const int n = (int)datos_->size();
    const double tv = tiempoVisible();
    const int tActual = (int)std::lround(tv);
    QFont f = font();
    f.setPointSizeF(8);
    p.setFont(f);

    int paso = (cw < 18) ? 2 : 1;
    for (int t = 0; t < n; t += paso) {
        p.setPen(t == tActual ? Tema::coral : Tema::textoSuave);
        QRectF celdaT(ANCHO_ETIQUETA + t * cw, 0, cw * paso, ALTO_CABECERA);
        p.drawText(celdaT, Qt::AlignLeft | Qt::AlignVCenter, QString::number(t));
    }

    for (int j = 0; j < (int)ps_->size(); ++j) {
        qreal y = ALTO_CABECERA + j * ALTO_FILA;
        p.setPen(Qt::NoPen);
        p.setBrush(Tema::colorProceso(j + 1));
        p.drawEllipse(QPointF(10, y + ALTO_FILA / 2.0), 5, 5);
        QFont fb = f;
        fb.setBold(true);
        p.setFont(fb);
        p.setPen(Tema::texto);
        p.drawText(QRectF(20, y, ANCHO_ETIQUETA - 22, ALTO_FILA), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromStdString((*ps_)[j].nombre));
        p.setFont(f);

        for (int t = 0; t < n; ++t) {
            Estado e = (*datos_)[t].estados[j];
            if (e == Estado::NoLlegado) {
                continue;
            }
            // Columnas ya ocurridas: color pleno. La del instante nuevo aparece
            // con la transición. Las futuras se insinúan muy tenues.
            double alfa = std::clamp(tv - t + 1.0, 0.0, 1.0);
            alfa = std::max(alfa, 0.12);
            QRectF celda(ANCHO_ETIQUETA + t * cw + 0.5, y + 4, cw - 1, ALTO_FILA - 8);
            QColor c = Tema::colorEstado(e);
            if (e == Estado::Terminado) {
                c = QColor(0xEC, 0xEE, 0xF3);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(conAlfa(c, alfa));
            p.drawRect(celda);
        }
    }

    QRectF columna(ANCHO_ETIQUETA + tv * cw, ALTO_CABECERA - 2, cw, ps_->size() * ALTO_FILA + 4);
    p.setPen(QPen(Tema::oscuro, 1.6));
    p.setBrush(Qt::NoBrush);
    p.drawRect(columna);

    qreal ly = ALTO_CABECERA + ps_->size() * ALTO_FILA + 18;
    qreal lx = ANCHO_ETIQUETA;
    struct Ley {
        Estado e;
        const char* texto;
    };
    const Ley leyenda[] = {{Estado::EsperandoMemoria, "Esperando memoria"},
                           {Estado::Listo, "Listo (en memoria)"},
                           {Estado::Ejecutando, "Ejecutando (CPU)"},
                           {Estado::Terminado, "Terminado"},
                           {Estado::Rechazado, "Rechazado"}};
    for (const Ley& l : leyenda) {
        QColor c = (l.e == Estado::Terminado) ? QColor(0xEC, 0xEE, 0xF3) : Tema::colorEstado(l.e);
        dibujarLeyenda(p, lx, ly, c, l.texto);
        lx += 150;
    }
}

void WidgetEstados::mousePressEvent(QMouseEvent* e) {
    if (datos_ == nullptr || datos_->empty()) {
        return;
    }
    int t = int((e->position().x() - ANCHO_ETIQUETA) / anchoCelda());
    if (t >= 0 && t < (int)datos_->size()) {
        emit instanteElegido(t);
    }
}

// =====================================================================
//                         BARRAS AGRUPADAS
// =====================================================================
WidgetBarras::WidgetBarras(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(260);
}

void WidgetBarras::setDatos(const QStringList& g, const std::vector<Serie>& s, const QString& u) {
    grupos_ = g;
    series_ = s;
    unidad_ = u;
    update();
}

void WidgetBarras::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (grupos_.isEmpty() || series_.empty()) {
        return;
    }

    double maximo = 1;
    for (const Serie& s : series_) {
        for (double v : s.valores) {
            maximo = std::max(maximo, v);
        }
    }
    maximo = std::ceil(maximo / 20.0) * 20.0;

    QRectF a(44, 34, width() - 60, height() - 70);
    QFont f = font();
    f.setPointSizeF(8);
    p.setFont(f);
    for (int k = 0; k <= 4; ++k) {
        double v = maximo * k / 4;
        qreal y = a.bottom() - a.height() * k / 4;
        p.setPen(QPen(QColor(0xEE, 0xF1, 0xF5), 1));
        p.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(0, y - 8, 38, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(v, 'f', 0) + unidad_);
    }

    const int G = grupos_.size();
    const int S = (int)series_.size();
    qreal anchoGrupo = a.width() / G;
    qreal anchoBarra = std::min<qreal>(30, anchoGrupo * 0.72 / S);
    for (int g = 0; g < G; ++g) {
        qreal x0 = a.left() + g * anchoGrupo + (anchoGrupo - anchoBarra * S - 5 * (S - 1)) / 2;
        for (int s = 0; s < S; ++s) {
            double v = (g < (int)series_[s].valores.size()) ? series_[s].valores[g] : 0;
            qreal h = a.height() * v / maximo;
            QRectF r(x0 + s * (anchoBarra + 5), a.bottom() - h, anchoBarra, h);
            p.setPen(Qt::NoPen);
            p.setBrush(series_[s].color);
            p.drawRoundedRect(r, 2, 2);
            p.setPen(Tema::texto);
            p.drawText(QRectF(r.left() - 10, r.top() - 16, r.width() + 20, 14), Qt::AlignCenter,
                       QString::number(v, 'f', 1));
        }
        QFont fb = f;
        fb.setBold(true);
        p.setFont(fb);
        p.setPen(Tema::texto);
        p.drawText(QRectF(a.left() + g * anchoGrupo, a.bottom() + 6, anchoGrupo, 16), Qt::AlignCenter, grupos_[g]);
        p.setFont(f);
    }

    qreal lx = a.left();
    for (const Serie& s : series_) {
        p.setPen(Qt::NoPen);
        p.setBrush(s.color);
        p.drawRoundedRect(QRectF(lx, 8, 12, 12), 2, 2);
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(lx + 17, 18), s.nombre);
        lx += 135;
    }
}
