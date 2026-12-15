#include "Componentes.h"
#include "Tema.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <algorithm>

// ======================= Tarjeta =======================
Tarjeta::Tarjeta(const QString& titulo, QWidget* parent) : QFrame(parent) {
    setObjectName("tarjeta");
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(18, 14, 18, 16);
    v->setSpacing(10);
    cabecera_ = new QHBoxLayout;
    auto* t = new QLabel(titulo);
    t->setObjectName("tituloTarjeta");
    cabecera_->addWidget(t);
    cabecera_->addStretch();
    v->addLayout(cabecera_);
    contenido_ = new QVBoxLayout;
    contenido_->setSpacing(8);
    v->addLayout(contenido_, 1);
}

// ======================= Banda =======================
BandaEncabezado::BandaEncabezado(const QString& titulo, const QString& subtitulo, QWidget* parent)
    : QWidget(parent) {
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(22, 18, 22, 0);
    v->setSpacing(16);

    auto* fila = new QHBoxLayout;
    auto* textos = new QVBoxLayout;
    textos->setSpacing(3);
    auto* t = new QLabel(titulo);
    t->setObjectName("tituloBanda");
    subtitulo_ = new QLabel(subtitulo);
    subtitulo_->setObjectName("subtituloBanda");
    textos->addWidget(t);
    textos->addWidget(subtitulo_);
    fila->addLayout(textos);
    fila->addStretch();
    derecha_ = new QHBoxLayout;
    derecha_->setSpacing(26);
    fila->addLayout(derecha_);
    v->addLayout(fila);

    filaKPI_ = new QHBoxLayout;
    filaKPI_->setSpacing(18);
    v->addLayout(filaKPI_);
}

void BandaEncabezado::setSubtitulo(const QString& s) {
    subtitulo_->setText(s);
}

void BandaEncabezado::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int h = height() - solape_;
    p.fillRect(QRect(0, 0, width(), h), Tema::oscuro);

    // Triángulos decorativos (como la plantilla)
    p.setClipRect(QRect(0, 0, width(), h));
    p.setPen(Qt::NoPen);
    const qreal w = width();
    p.setBrush(QColor(255, 255, 255, 14));
    p.drawPolygon(QPolygonF() << QPointF(w * 0.30, 0) << QPointF(w * 0.62, 0) << QPointF(w * 0.46, h * 1.1));
    p.setBrush(QColor(255, 255, 255, 22));
    p.drawPolygon(QPolygonF() << QPointF(w * 0.50, 0) << QPointF(w * 0.70, 0) << QPointF(w * 0.60, h * 0.85));
    p.setBrush(QColor(255, 255, 255, 10));
    p.drawPolygon(QPolygonF() << QPointF(w * 0.78, 0) << QPointF(w * 1.0, 0) << QPointF(w * 1.0, h * 0.55));
}

// ======================= KPI =======================
TarjetaKPI::TarjetaKPI(const QString& titulo, const QString& lateral, Forma forma, QWidget* parent)
    : QWidget(parent), titulo_(titulo), lateral_(lateral), forma_(forma) {
    setMinimumSize(190, 104);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void TarjetaKPI::setValor(const QString& valor, const QString& pastilla, const QString& detalle) {
    valor_ = valor;
    pastilla_ = pastilla;
    detalle_ = detalle;
    update();
}

void TarjetaKPI::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = rect().adjusted(0, 0, -1, -1);
    p.setPen(Qt::NoPen);
    p.setBrush(Tema::coral);
    p.drawRoundedRect(r, 3, 3);

    // Figura de marca de agua (arriba a la derecha)
    p.save();
    QColor marca(255, 255, 255, 55);
    p.setPen(QPen(marca, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    const qreal L = std::min<qreal>(22.0, r.width() * 0.085);
    const qreal cx = r.right() - 34 - L * 1.6;
    const qreal cy = 26;
    switch (forma_) {
    case Forma::Cubo: {
        QPolygonF top;
        top << QPointF(cx, cy - L * 0.6) << QPointF(cx + L, cy - L * 0.1) << QPointF(cx, cy + L * 0.4)
            << QPointF(cx - L, cy - L * 0.1);
        p.drawPolygon(top);
        p.drawLine(QPointF(cx - L, cy - L * 0.1), QPointF(cx - L, cy + L * 0.9));
        p.drawLine(QPointF(cx + L, cy - L * 0.1), QPointF(cx + L, cy + L * 0.9));
        p.drawLine(QPointF(cx, cy + L * 0.4), QPointF(cx, cy + L * 1.4));
        p.drawLine(QPointF(cx - L, cy + L * 0.9), QPointF(cx, cy + L * 1.4));
        p.drawLine(QPointF(cx + L, cy + L * 0.9), QPointF(cx, cy + L * 1.4));
        break;
    }
    case Forma::Capas:
        for (int i = 0; i < 3; ++i) {
            qreal y = cy - L * 0.5 + i * L * 0.45;
            QPolygonF c;
            c << QPointF(cx - L, y) << QPointF(cx, y + L * 0.45) << QPointF(cx + L, y);
            p.drawPolyline(c);
        }
        break;
    case Forma::Diamante: {
        p.translate(cx, cy + 4);
        p.rotate(45);
        p.drawRoundedRect(QRectF(-L * 0.8, -L * 0.8, L * 1.6, L * 1.6), 3, 3);
        p.drawRoundedRect(QRectF(-L * 0.4, -L * 0.4, L * 0.8, L * 0.8), 2, 2);
        break;
    }
    case Forma::Check:
        p.setBrush(QColor(255, 255, 255, 40));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(cx - L * 1.1, cy - L * 1.1, L * 2.2, L * 1.8), 2, 2);
        p.setPen(QPen(QColor(255, 255, 255, 120), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF() << QPointF(cx - L * 0.5, cy - L * 0.25) << QPointF(cx - L * 0.1, cy + L * 0.2)
                                   << QPointF(cx + L * 0.6, cy - L * 0.6));
        break;
    }
    p.restore();

    // Etiqueta vertical a la derecha
    p.save();
    QFont fl = font();
    fl.setPointSizeF(8);
    fl.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    p.setFont(fl);
    p.setPen(QColor(255, 255, 255, 150));
    p.translate(r.right() - 16, r.center().y());
    p.rotate(-90);
    p.drawText(QRectF(-r.height() / 2, -8, r.height(), 16), Qt::AlignCenter, lateral_.toUpper());
    p.restore();

    // Título, valor, pastilla y detalle
    QFont f = font();
    f.setPointSizeF(8.5);
    f.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
    p.setFont(f);
    p.setPen(QColor(255, 255, 255, 215));
    QFontMetrics fmT(f);
    qreal anchoTitulo = r.width() - 40;
    QString titulo = fmT.elidedText(titulo_.toUpper(), Qt::ElideRight, (int)anchoTitulo);
    p.drawText(QRectF(16, 14, anchoTitulo, 16), Qt::AlignLeft | Qt::AlignVCenter, titulo);

    QFont fv = font();
    fv.setPointSizeF(18);
    fv.setWeight(QFont::Medium);
    p.setFont(fv);
    p.setPen(Qt::white);
    p.drawText(QRectF(16, 32, r.width() - 60, 34), Qt::AlignLeft | Qt::AlignVCenter, valor_);

    QFont fp = font();
    fp.setPointSizeF(7.5);
    fp.setBold(true);
    p.setFont(fp);
    QFontMetrics fmP(fp);
    const qreal wp = fmP.horizontalAdvance(pastilla_) + 12;
    QRectF pas(16, 76, wp, 16);
    if (!pastilla_.isEmpty()) {
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawRoundedRect(pas, 2, 2);
        p.setPen(Tema::coral);
        p.drawText(pas, Qt::AlignCenter, pastilla_);
    }
    QFont fd = font();
    fd.setPointSizeF(8.5);
    p.setFont(fd);
    p.setPen(QColor(255, 255, 255, 230));
    QFontMetrics fmD(fd);
    qreal anchoDetalle = r.width() - pas.right() - 36;
    QString detalle = fmD.elidedText(detalle_, Qt::ElideRight, (int)anchoDetalle);
    p.drawText(QRectF(pas.right() + 8, 74, anchoDetalle, 20), Qt::AlignLeft | Qt::AlignVCenter, detalle);
}

// ======================= Delegados =======================
void DelegadoEstado::paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const {
    QVariant v = idx.data(RolEstado);
    if (!v.isValid()) {
        QStyledItemDelegate::paint(p, opt, idx);
        return;
    }
    if (opt.state & QStyle::State_Selected) {
        p->fillRect(opt.rect, Tema::coralSuave);
    }

    Estado e = static_cast<Estado>(v.toInt());
    QString texto = QString::fromStdString(nombreEstado(e));
    QColor c = Tema::colorEstado(e);

    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    QFont f = opt.font;
    f.setPointSizeF(8);
    f.setBold(true);
    p->setFont(f);
    QFontMetrics fm(f);
    int w = fm.horizontalAdvance(texto) + 18, h = 20;
    QRectF r(opt.rect.left() + 6, opt.rect.center().y() - h / 2.0, w, h);
    QColor fondo = c;
    fondo.setAlpha(38);
    p->setPen(Qt::NoPen);
    p->setBrush(fondo);
    p->drawRoundedRect(r, h / 2.0, h / 2.0);
    p->setPen(c.darker(115));
    p->drawText(r, Qt::AlignCenter, texto);
    p->restore();
}

QSize DelegadoEstado::sizeHint(const QStyleOptionViewItem& opt, const QModelIndex& idx) const {
    QSize s = QStyledItemDelegate::sizeHint(opt, idx);
    return QSize(std::max(s.width(), 150), std::max(s.height(), 34));
}

void DelegadoProceso::paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const {
    QVariant v = idx.data(RolPid);
    if (!v.isValid()) {
        QStyledItemDelegate::paint(p, opt, idx);
        return;
    }
    if (opt.state & QStyle::State_Selected) {
        p->fillRect(opt.rect, Tema::coralSuave);
    }
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    QColor c = Tema::colorProceso(v.toInt());
    QRectF circ(opt.rect.left() + 8, opt.rect.center().y() - 13, 26, 26);
    p->setPen(Qt::NoPen);
    p->setBrush(c);
    p->drawEllipse(circ);
    QFont f = opt.font;
    f.setBold(true);
    f.setPointSizeF(8);
    p->setFont(f);
    p->setPen(Qt::white);
    QString nom = idx.data(Qt::DisplayRole).toString();
    p->drawText(circ, Qt::AlignCenter, nom.left(3));
    QFont f2 = opt.font;
    p->setFont(f2);
    p->setPen(Tema::texto);
    p->drawText(QRectF(circ.right() + 8, opt.rect.top(), opt.rect.width() - 44, opt.rect.height()),
                Qt::AlignLeft | Qt::AlignVCenter, nom);
    p->restore();
}
