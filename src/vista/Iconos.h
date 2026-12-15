#pragma once
#include <QColor>
#include <QIcon>
#include <QString>

// Íconos vectoriales dibujados con QPainter (no dependen de archivos ni de fuentes)
namespace Iconos {
QIcon crear(const QString& nombre, const QColor& color, int lado = 18);
QIcon punto(const QColor& color, int lado = 12);
}  // namespace Iconos
