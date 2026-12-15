#include "Tema.h"
#include <QApplication>
#include <QFont>
#include <QFontDatabase>

namespace Tema {

QColor colorProceso(int pid) {
    static const QColor paleta[] = {
        {0x29, 0xBB, 0xE3}, {0x6C, 0x7A, 0xE0}, {0x02, 0xC5, 0x8D}, {0xF5, 0x8F, 0x4E}, {0xA4, 0x6C, 0xF0},
        {0x26, 0xA6, 0x9A}, {0xE8, 0x6F, 0xA8}, {0x45, 0x8B, 0xE8}, {0x8B, 0xB9, 0x3F}, {0x5C, 0x6B, 0x8A},
    };
    if (pid < 1) {
        return textoSuave;
    }
    return paleta[(pid - 1) % 10];
}

QColor colorEstado(Estado e) {
    switch (e) {
    case Estado::NoLlegado:
        return QColor(0xD5, 0xDA, 0xE3);
    case Estado::EsperandoMemoria:
        return ambar;
    case Estado::Listo:
        return cian;
    case Estado::Ejecutando:
        return verde;
    case Estado::Terminado:
        return QColor(0x5B, 0x64, 0x78);
    case Estado::Rechazado:
        return rojo;
    }
    return textoSuave;
}

QString hojaDeEstilo() {
    return QStringLiteral(R"(
* { font-family: "Roboto", "Noto Sans", "DejaVu Sans", sans-serif; }
QWidget { color: #2A3142; font-size: 13px; }
QMainWindow, QWidget#pagina { background: #F2F4F9; }
QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: none; }

/* ---------- Barra lateral ---------- */
QFrame#sidebar { background: #FFFFFF; border-right: 1px solid #E6E9F0; }
QLabel#logo { font-size: 21px; color: #2A3142; padding: 18px 0 14px 0; }
QLabel#seccion { color: #A3ACBA; font-size: 10px; font-weight: bold; padding: 14px 0 6px 22px; }
QPushButton#nav { text-align: left; padding: 11px 18px 11px 22px; border: none;
                  border-left: 3px solid transparent; background: transparent;
                  color: #5B6473; font-size: 13px; }
QPushButton#nav:hover { color: #F16C69; }
QPushButton#nav:checked { color: #F16C69; background: #FDF2F2; border-left: 3px solid #F16C69; }
QLabel#insignia { border-radius: 3px; padding: 1px 6px; font-size: 10px; font-weight: bold; color: white; }

/* ---------- Barra superior ---------- */
QFrame#topbar { background: #F16C69; }
QToolButton#menu { border: none; background: transparent; padding: 4px; }
QPushButton#btnTop { background: rgba(255,255,255,0.22); color: white; border: none;
                     border-radius: 3px; padding: 7px 16px; font-weight: 500; }
QPushButton#btnTop:hover { background: rgba(255,255,255,0.34); }
QLabel#topTexto { color: rgba(255,255,255,0.92); font-size: 12px; }
QLabel#avatar { background: white; color: #F16C69; border-radius: 17px; font-weight: bold; }

/* ---------- Banda oscura ---------- */
QLabel#tituloBanda { color: #FFFFFF; font-size: 17px; font-weight: 500; }
QLabel#subtituloBanda { color: rgba(255,255,255,0.65); font-size: 12px; }
QLabel#datoBanda { color: #FFFFFF; font-size: 18px; font-weight: 500; }
QLabel#etiquetaBanda { color: rgba(255,255,255,0.6); font-size: 10px; }

/* ---------- Tarjetas ---------- */
QFrame#tarjeta { background: #FFFFFF; border: 1px solid #E6E9F0; border-radius: 4px; }
QLabel#tituloTarjeta { font-size: 14px; font-weight: 500; color: #2A3142; }
QLabel#ayuda { color: #8A94A6; font-size: 12px; }
QLabel#formula { color: #2A3142; font-size: 14px; }

/* ---------- Botones ---------- */
QPushButton#primario { background: #F16C69; color: white; border: none; border-radius: 3px;
                       padding: 9px 20px; font-weight: 500; }
QPushButton#primario:hover { background: #E25A57; }
QPushButton#secundario { background: white; color: #F16C69; border: 1px solid #F16C69;
                         border-radius: 3px; padding: 8px 14px; }
QPushButton#secundario:hover { background: #FDF2F2; }
QPushButton#control { background: #F4F6FA; border: 1px solid #E1E5EC; border-radius: 3px;
                      padding: 6px 10px; min-width: 22px; }
QPushButton#control:hover { border-color: #F16C69; }
QPushButton#control:checked { background: #F16C69; border-color: #F16C69; }

/* ---------- Entradas ---------- */
QComboBox, QSpinBox, QLineEdit { border: 1px solid #DDE2EA; border-radius: 3px; padding: 5px 8px;
                                 background: white; min-height: 22px; }
QComboBox:focus, QSpinBox:focus, QLineEdit:focus { border-color: #F16C69; }
QComboBox:disabled, QSpinBox:disabled, QLineEdit:disabled { background: #F4F6FA; color: #A3ACBA; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right;
                       width: 24px; border: none; }
QComboBox::down-arrow { image: url(:/flecha_abajo.svg); width: 10px; height: 10px; }
QSpinBox::up-button, QSpinBox::down-button { subcontrol-origin: border; width: 20px; border: none;
                                             background: transparent; }
QSpinBox::up-button { subcontrol-position: top right; }
QSpinBox::down-button { subcontrol-position: bottom right; }
QSpinBox::up-arrow { image: url(:/flecha_arriba.svg); width: 8px; height: 8px; }
QSpinBox::down-arrow { image: url(:/flecha_abajo.svg); width: 8px; height: 8px; }
QComboBox QAbstractItemView { border: 1px solid #DDE2EA; selection-background-color: #FDF2F2;
                              selection-color: #F16C69; outline: none; }
QLabel#campo { color: #5B6473; font-size: 12px; }

/* ---------- Tablas ---------- */
QTableWidget { border: none; gridline-color: #EEF1F5; background: white;
               selection-background-color: #FDF2F2; selection-color: #2A3142; }
QTableWidget::item { padding: 4px; }
QHeaderView::section { background: white; border: none; border-bottom: 2px solid #EEF1F5;
                       padding: 8px 6px; font-weight: 500; color: #2A3142; }
QTableCornerButton::section { background: white; border: none; }

/* ---------- Slider de tiempo ---------- */
QSlider::groove:horizontal { height: 4px; background: #E6E9F0; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #F16C69; border-radius: 2px; }
QSlider::handle:horizontal { background: white; border: 2px solid #F16C69; width: 14px;
                             height: 14px; margin: -7px 0; border-radius: 9px; }

/* ---------- Chips ---------- */
QLabel#chip { background: #F4F6FA; border-radius: 11px; padding: 4px 12px; color: #5B6473; }
QLabel#chipOk { background: #E3F8F1; border-radius: 11px; padding: 4px 12px; color: #01986D; }
QLabel#chipMal { background: #FDECEE; border-radius: 11px; padding: 4px 12px; color: #D83A55; }
QLabel#chipT { background: #F16C69; border-radius: 11px; padding: 4px 12px; color: white; font-weight: bold; }

/* ---------- Bitácora ---------- */
QListWidget#bitacora { border: none; background: white; outline: none; }
QListWidget#bitacora::item { padding: 6px 2px; border-bottom: 1px solid #F1F3F7; }
QListWidget#bitacora::item:selected { background: #FDF2F2; color: #2A3142; }

/* ---------- Barras de desplazamiento ---------- */
QScrollBar:vertical { background: transparent; width: 8px; margin: 0; }
QScrollBar::handle:vertical { background: #CDD3DD; border-radius: 4px; min-height: 30px; }
QScrollBar:horizontal { background: transparent; height: 8px; margin: 0; }
QScrollBar::handle:horizontal { background: #CDD3DD; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

QToolTip { background: #2F3545; color: white; border: none; padding: 6px; }
QMessageBox QLabel { color: #2A3142; }
)");
}

void aplicar(QApplication& app) {
    QFont f("Roboto", 10);
    f.setStyleHint(QFont::SansSerif);
    app.setFont(f);
    app.setStyleSheet(hojaDeEstilo());
}

}  // namespace Tema
