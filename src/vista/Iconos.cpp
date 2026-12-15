#include "Iconos.h"
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <cmath>

namespace Iconos {

QIcon crear(const QString& n, const QColor& c, int lado) {
    const qreal dpr = 2.0;
    QPixmap pm(int(lado * dpr), int(lado * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(c, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const qreal s = lado, m = s * 0.16, w = s - 2 * m;

    if (n == "tablero") {  // 4 cuadros
        qreal g = w * 0.12, q = (w - g) / 2;
        p.drawRoundedRect(QRectF(m, m, q, q), 1.5, 1.5);
        p.drawRoundedRect(QRectF(m + q + g, m, q, q), 1.5, 1.5);
        p.drawRoundedRect(QRectF(m, m + q + g, q, q), 1.5, 1.5);
        p.drawRoundedRect(QRectF(m + q + g, m + q + g, q, q), 1.5, 1.5);
    } else if (n == "ajustes") {  // deslizadores
        for (int i = 0; i < 3; ++i) {
            qreal y = m + w * (0.15 + 0.35 * i);
            p.drawLine(QPointF(m, y), QPointF(m + w, y));
            qreal x = m + w * (i == 1 ? 0.7 : (i == 0 ? 0.3 : 0.5));
            p.setBrush(Qt::white);
            p.drawEllipse(QPointF(x, y), s * 0.09, s * 0.09);
            p.setBrush(Qt::NoBrush);
        }
    } else if (n == "tabla") {  // cuadrícula
        p.drawRoundedRect(QRectF(m, m, w, w), 1.5, 1.5);
        p.drawLine(QPointF(m, m + w / 3), QPointF(m + w, m + w / 3));
        p.drawLine(QPointF(m, m + 2 * w / 3), QPointF(m + w, m + 2 * w / 3));
        p.drawLine(QPointF(m + w / 3, m), QPointF(m + w / 3, m + w));
    } else if (n == "libro") {
        QPainterPath a;
        a.moveTo(s / 2, m + w * 0.15);
        a.cubicTo(s / 2 - w * 0.2, m, m, m, m, m + w * 0.1);
        a.lineTo(m, m + w * 0.9);
        a.cubicTo(m, m + w * 0.8, s / 2 - w * 0.2, m + w * 0.8, s / 2, m + w);
        a.cubicTo(s / 2 + w * 0.2, m + w * 0.8, m + w, m + w * 0.8, m + w, m + w * 0.9);
        a.lineTo(m + w, m + w * 0.1);
        a.cubicTo(m + w, m, s / 2 + w * 0.2, m, s / 2, m + w * 0.15);
        p.drawPath(a);
        p.drawLine(QPointF(s / 2, m + w * 0.15), QPointF(s / 2, m + w));
    } else if (n == "memoria") {  // chip de RAM
        p.drawRoundedRect(QRectF(m + w * 0.15, m + w * 0.15, w * 0.7, w * 0.7), 2, 2);
        p.drawRect(QRectF(m + w * 0.35, m + w * 0.35, w * 0.3, w * 0.3));
        for (int i = 0; i < 3; ++i) {
            qreal k = m + w * (0.3 + 0.2 * i);
            p.drawLine(QPointF(k, m), QPointF(k, m + w * 0.15));
            p.drawLine(QPointF(k, m + w * 0.85), QPointF(k, m + w));
            p.drawLine(QPointF(m, k), QPointF(m + w * 0.15, k));
            p.drawLine(QPointF(m + w * 0.85, k), QPointF(m + w, k));
        }
    } else if (n == "menu") {
        for (int i = 0; i < 3; ++i) {
            qreal y = m + w * (0.2 + 0.3 * i);
            p.drawLine(QPointF(m, y), QPointF(m + w, y));
        }
    } else if (n == "play" || n == "siguiente" || n == "anterior" || n == "inicio" || n == "fin") {
        p.setBrush(c);
        p.setPen(Qt::NoPen);
        bool izq = (n == "anterior" || n == "inicio");
        qreal x0 = m + w * 0.22, x1 = m + w * 0.82;
        QPolygonF tri;
        if (izq) {
            tri << QPointF(x1, m + w * 0.1) << QPointF(x1, m + w * 0.9) << QPointF(x0, s / 2);
        } else {
            tri << QPointF(x0, m + w * 0.1) << QPointF(x0, m + w * 0.9) << QPointF(x1, s / 2);
        }
        p.drawPolygon(tri);
        if (n == "inicio") {
            p.drawRect(QRectF(m + w * 0.05, m + w * 0.1, w * 0.13, w * 0.8));
        }
        if (n == "fin") {
            p.drawRect(QRectF(m + w * 0.82, m + w * 0.1, w * 0.13, w * 0.8));
        }
    } else if (n == "pausa") {
        p.setBrush(c);
        p.setPen(Qt::NoPen);
        p.drawRect(QRectF(m + w * 0.18, m + w * 0.1, w * 0.22, w * 0.8));
        p.drawRect(QRectF(m + w * 0.6, m + w * 0.1, w * 0.22, w * 0.8));
    } else if (n == "mas") {
        p.drawLine(QPointF(s / 2, m + w * 0.1), QPointF(s / 2, m + w * 0.9));
        p.drawLine(QPointF(m + w * 0.1, s / 2), QPointF(m + w * 0.9, s / 2));
    } else if (n == "basura") {
        p.drawLine(QPointF(m, m + w * 0.18), QPointF(m + w, m + w * 0.18));
        p.drawLine(QPointF(m + w * 0.38, m), QPointF(m + w * 0.62, m));
        p.drawRoundedRect(QRectF(m + w * 0.15, m + w * 0.18, w * 0.7, w * 0.82), 1.5, 1.5);
    } else if (n == "estrella") {
        QPolygonF e;
        for (int i = 0; i < 10; ++i) {
            qreal r = (i % 2 == 0) ? w / 2 : w / 4.6;
            qreal a = -M_PI / 2 + i * M_PI / 5;
            e << QPointF(s / 2 + r * std::cos(a), s / 2 + r * std::sin(a));
        }
        p.drawPolygon(e);
    } else if (n == "pulso") {  // monitor con línea de actividad
        p.drawRoundedRect(QRectF(m, m + w * 0.05, w, w * 0.7), 2, 2);
        p.drawLine(QPointF(s / 2, m + w * 0.75), QPointF(s / 2, m + w * 0.95));
        p.drawLine(QPointF(m + w * 0.25, m + w * 0.95), QPointF(m + w * 0.75, m + w * 0.95));
        QPolygonF linea;
        linea << QPointF(m + w * 0.1, m + w * 0.42) << QPointF(m + w * 0.35, m + w * 0.42)
              << QPointF(m + w * 0.45, m + w * 0.2) << QPointF(m + w * 0.58, m + w * 0.6)
              << QPointF(m + w * 0.66, m + w * 0.42) << QPointF(m + w * 0.9, m + w * 0.42);
        p.drawPolyline(linea);
    } else if (n == "grafico") {
        p.drawLine(QPointF(m, m + w), QPointF(m + w, m + w));
        for (int i = 0; i < 3; ++i) {
            qreal h = w * (0.35 + 0.25 * ((i + 1) % 3));
            qreal x = m + w * (0.12 + 0.3 * i);
            p.drawRect(QRectF(x, m + w - h, w * 0.18, h));
        }
    }
    p.end();
    return QIcon(pm);
}

QIcon punto(const QColor& c, int lado) {
    const qreal dpr = 2.0;
    QPixmap pm(int(lado * dpr), int(lado * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    QColor halo = c;
    halo.setAlpha(60);
    p.setBrush(halo);
    p.drawEllipse(QRectF(0, 0, lado, lado));
    p.setBrush(c);
    p.drawEllipse(QRectF(lado * 0.25, lado * 0.25, lado * 0.5, lado * 0.5));
    return QIcon(pm);
}

}  // namespace Iconos
