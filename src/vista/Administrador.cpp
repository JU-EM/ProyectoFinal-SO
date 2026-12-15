#include "Administrador.h"
#include "Tema.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

static double mezclar(double a, double b, double p) {
    return a + (b - a) * p;
}

// =====================================================================
//                    GRÁFICA GRANDE DE RENDIMIENTO
// =====================================================================
WidgetRendimiento::WidgetRendimiento(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(330);
}

void WidgetRendimiento::setSerie(const QString& titulo, const QString& subtitulo,
                                 const std::vector<double>& valores, const QColor& color) {
    titulo_ = titulo;
    subtitulo_ = subtitulo;
    valores_ = valores;
    color_ = color;
    update();
}

void WidgetRendimiento::setInstante(int t) {
    tDesde_ = tiempoVisible();
    tHasta_ = t;
    progreso_ = 0.0;
    update();
}

void WidgetRendimiento::setProgreso(double p) {
    progreso_ = p;
    update();
}

double WidgetRendimiento::tiempoVisible() const {
    return mezclar(tDesde_, tHasta_, progreso_);
}

double WidgetRendimiento::valorEn(double t) const {
    if (valores_.empty()) {
        return 0.0;
    }
    int n = (int)valores_.size() - 1;
    int t0 = std::clamp((int)std::floor(t), 0, n);
    int t1 = std::min(t0 + 1, n);
    return mezclar(valores_[t0], valores_[t1], t - t0);
}

void WidgetRendimiento::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (valores_.empty()) {
        return;
    }
    const double tv = tiempoVisible();

    // Encabezado: título a la izquierda, valor actual grande a la derecha
    QFont ft = font();
    ft.setPointSizeF(15);
    ft.setWeight(QFont::Medium);
    p.setFont(ft);
    p.setPen(Tema::texto);
    p.drawText(QRectF(0, 0, width() / 2.0, 28), Qt::AlignLeft | Qt::AlignVCenter, titulo_);
    p.setPen(color_.darker(115));
    QString actual = QString::number(valorEn(tv), 'f', 1) + " %";
    p.drawText(QRectF(width() / 2.0, 0, width() / 2.0, 28), Qt::AlignRight | Qt::AlignVCenter, actual);
    QFont fs = font();
    fs.setPointSizeF(8.5);
    p.setFont(fs);
    p.setPen(Tema::textoSuave);
    p.drawText(QRectF(0, 28, width(), 18), Qt::AlignLeft | Qt::AlignVCenter, subtitulo_);

    // Área del gráfico (cuadrícula fina, como el Administrador de tareas)
    QRectF a(0, 56, width() - 1, height() - 82);
    QColor fondo = color_;
    fondo.setAlpha(10);
    p.setPen(QPen(color_.lighter(130), 1));
    p.setBrush(fondo);
    p.drawRect(a);
    QColor rejilla = color_;
    rejilla.setAlpha(35);
    p.setPen(QPen(rejilla, 1));
    for (int k = 1; k < 10; ++k) {
        qreal y = a.top() + a.height() * k / 10.0;
        p.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
    }
    const int n = std::max(1, (int)valores_.size() - 1);
    int pasoX = std::max(1, n / 20);
    for (int t = pasoX; t < n; t += pasoX) {
        qreal x = a.left() + a.width() * t / n;
        p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
    }

    auto X = [&](double t) {
        return a.left() + a.width() * t / n;
    };
    auto Y = [&](double v) {
        return a.bottom() - a.height() * v / 100.0;
    };

    // Curva hasta el tiempo visible (crece en vivo)
    QPainterPath linea;
    QPainterPath area;
    area.moveTo(X(0), a.bottom());
    linea.moveTo(X(0), Y(valores_[0]));
    area.lineTo(X(0), Y(valores_[0]));
    int tEntero = (int)std::floor(tv);
    for (int t = 1; t <= tEntero && t <= n; ++t) {
        linea.lineTo(X(t), Y(valores_[t]));
        area.lineTo(X(t), Y(valores_[t]));
    }
    linea.lineTo(X(tv), Y(valorEn(tv)));
    area.lineTo(X(tv), Y(valorEn(tv)));
    area.lineTo(X(tv), a.bottom());
    area.closeSubpath();
    QColor relleno = color_;
    relleno.setAlpha(60);
    p.setPen(Qt::NoPen);
    p.setBrush(relleno);
    p.drawPath(area);
    p.setPen(QPen(color_, 2));
    p.setBrush(Qt::NoBrush);
    p.drawPath(linea);

    // Punto actual
    p.setPen(QPen(Qt::white, 2));
    p.setBrush(color_);
    p.drawEllipse(QPointF(X(tv), Y(valorEn(tv))), 4.5, 4.5);

    // Pie: escala
    p.setFont(fs);
    p.setPen(Tema::textoSuave);
    p.drawText(QRectF(a.left(), a.bottom() + 4, 200, 16), Qt::AlignLeft | Qt::AlignVCenter,
               QString("0 … %1 unidades de tiempo").arg(n));
    p.drawText(QRectF(a.right() - 200, a.bottom() + 4, 200, 16), Qt::AlignRight | Qt::AlignVCenter,
               "100 % arriba · 0 % abajo");
}

// =====================================================================
//                     TARJETA PEQUEÑA CON MINI GRÁFICA
// =====================================================================
TarjetaMetrica::TarjetaMetrica(const QString& titulo, const QColor& color, QWidget* parent)
    : QWidget(parent), titulo_(titulo), color_(color) {
    setFixedHeight(84);
    setMinimumWidth(250);
    setCursor(Qt::PointingHandCursor);
}

void TarjetaMetrica::setDatos(const std::vector<double>* valores, int t, const QString& valor,
                              const QString& detalle) {
    valores_ = valores;
    t_ = t;
    valor_ = valor;
    detalle_ = detalle;
    update();
}

void TarjetaMetrica::setSeleccionada(bool s) {
    seleccionada_ = s;
    update();
}

void TarjetaMetrica::mousePressEvent(QMouseEvent*) {
    if (alClic_) {
        alClic_();
    }
}

void TarjetaMetrica::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = rect().adjusted(0.5, 0.5, -0.5, -0.5);
    if (seleccionada_) {
        QColor fondo = color_;
        fondo.setAlpha(28);
        p.setPen(QPen(color_, 1.5));
        p.setBrush(fondo);
    } else {
        p.setPen(QPen(Tema::borde, 1));
        p.setBrush(Qt::white);
    }
    p.drawRoundedRect(r, 4, 4);

    // Mini gráfica a la izquierda
    QRectF mini(10, 12, 74, r.height() - 24);
    p.setPen(QPen(color_.lighter(120), 1));
    p.setBrush(Qt::white);
    p.drawRect(mini);
    if (valores_ != nullptr && !valores_->empty()) {
        int n = std::max(1, (int)valores_->size() - 1);
        QPainterPath area;
        area.moveTo(mini.left(), mini.bottom());
        for (int t = 0; t <= std::min(t_, n); ++t) {
            qreal x = mini.left() + mini.width() * t / n;
            qreal y = mini.bottom() - mini.height() * (*valores_)[t] / 100.0;
            area.lineTo(x, y);
        }
        qreal xFin = mini.left() + mini.width() * std::min(t_, n) / n;
        area.lineTo(xFin, mini.bottom());
        area.closeSubpath();
        QColor relleno = color_;
        relleno.setAlpha(120);
        p.setPen(QPen(color_, 1));
        p.setBrush(relleno);
        p.drawPath(area);
    }

    // Textos
    QFont ft = font();
    ft.setPointSizeF(11);
    ft.setWeight(QFont::Medium);
    p.setFont(ft);
    p.setPen(Tema::texto);
    p.drawText(QRectF(96, 10, r.width() - 104, 22), Qt::AlignLeft | Qt::AlignVCenter, titulo_);
    QFont fv = font();
    fv.setPointSizeF(10);
    p.setFont(fv);
    p.setPen(color_.darker(115));
    p.drawText(QRectF(96, 32, r.width() - 104, 20), Qt::AlignLeft | Qt::AlignVCenter, valor_);
    QFont fd = font();
    fd.setPointSizeF(8);
    p.setFont(fd);
    p.setPen(Tema::textoSuave);
    p.drawText(QRectF(96, 52, r.width() - 104, 18), Qt::AlignLeft | Qt::AlignVCenter, detalle_);
}

// =====================================================================
//                       CELDA CON BARRA DE FONDO
// =====================================================================
void DelegadoBarra::paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const {
    QVariant v = idx.data(RolValor);
    if (!v.isValid()) {
        QStyledItemDelegate::paint(p, opt, idx);
        return;
    }
    double valor = std::clamp(v.toDouble(), 0.0, 100.0);
    p->save();
    if (opt.state & QStyle::State_Selected) {
        p->fillRect(opt.rect, Tema::coralSuave);
    }
    // Fondo ámbar más intenso cuanto mayor es el uso (como en Windows)
    QColor calor = Tema::ambar;
    calor.setAlphaF(0.08 + 0.42 * valor / 100.0);
    QRect celda = opt.rect.adjusted(2, 4, -2, -4);
    p->fillRect(celda, calor);
    QRect barra = celda;
    barra.setWidth((int)(celda.width() * valor / 100.0));
    QColor colorBarra = Tema::ambar;
    colorBarra.setAlpha(110);
    p->fillRect(barra, colorBarra);
    p->setPen(Tema::texto);
    QString texto = idx.data(RolTexto).toString();
    p->drawText(celda.adjusted(0, 0, -8, 0), Qt::AlignRight | Qt::AlignVCenter, texto);
    p->restore();
}

// =====================================================================
//                       ELEMENTO NUMÉRICO
// =====================================================================
ItemNumerico::ItemNumerico(double valor, const QString& texto) : QTableWidgetItem(texto) {
    setData(RolOrden, valor);
    setFlags(flags() & ~Qt::ItemIsEditable);
    setTextAlignment(Qt::AlignCenter);
}

bool ItemNumerico::operator<(const QTableWidgetItem& otro) const {
    QVariant a = data(RolOrden);
    QVariant b = otro.data(RolOrden);
    if (a.isValid() && b.isValid()) {
        return a.toDouble() < b.toDouble();
    }
    return QTableWidgetItem::operator<(otro);
}
