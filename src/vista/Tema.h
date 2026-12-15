#pragma once
#include <QColor>
#include <QString>
#include "../modelo/Proceso.h"

class QApplication;

// Paleta y estilo visual (referencia: plantilla Agroxa, Material Design)
namespace Tema {
inline const QColor coral{0xF1, 0x6C, 0x69};  // color principal
inline const QColor coralOscuro{0xE2, 0x5A, 0x57};
inline const QColor coralSuave{0xFD, 0xEE, 0xEE};
inline const QColor cian{0x29, 0xBB, 0xE3};   // color secundario
inline const QColor ambar{0xF5, 0xA6, 0x23};  // advertencias (FE)
inline const QColor verde{0x02, 0xC5, 0x8D};
inline const QColor rojo{0xEC, 0x45, 0x61};
inline const QColor oscuro{0x2F, 0x35, 0x45};  // banda superior
inline const QColor texto{0x2A, 0x31, 0x42};
inline const QColor textoSuave{0x8A, 0x94, 0xA6};
inline const QColor borde{0xE6, 0xE9, 0xF0};
inline const QColor fondo{0xF2, 0xF4, 0xF9};
inline const QColor libre{0xF1, 0xF3, 0xF7};

QColor colorProceso(int pid);     // un color distinto por proceso
QColor colorEstado(Estado e);     // color de cada estado del proceso
QString hojaDeEstilo();           // QSS de toda la aplicación
void aplicar(QApplication& app);  // fuente + estilo
}  // namespace Tema
