#pragma once
#include <QStyledItemDelegate>
#include <QTableWidgetItem>
#include <QWidget>
#include <functional>
#include <vector>

// Piezas del "Administrador de procesos" (estilo Administrador de tareas de Windows)

// ===== Gráfica grande de rendimiento: % a lo largo del tiempo =====
class WidgetRendimiento : public QWidget {
public:
    explicit WidgetRendimiento(QWidget* parent = nullptr);
    void setSerie(const QString& titulo, const QString& subtitulo, const std::vector<double>& valores,
                  const QColor& color);
    void setInstante(int t);
    void setProgreso(double p);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    double tiempoVisible() const;
    double valorEn(double t) const;

    QString titulo_;
    QString subtitulo_;
    std::vector<double> valores_;
    QColor color_;
    double tDesde_ = 0;
    double tHasta_ = 0;
    double progreso_ = 1.0;
};

// ===== Tarjeta pequeña seleccionable con mini gráfica (lista de la izquierda) =====
class TarjetaMetrica : public QWidget {
public:
    TarjetaMetrica(const QString& titulo, const QColor& color, QWidget* parent = nullptr);
    void setDatos(const std::vector<double>* valores, int t, const QString& valor, const QString& detalle);
    void setSeleccionada(bool s);
    void setAlClic(std::function<void()> f) { alClic_ = std::move(f); }

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;

private:
    QString titulo_;
    QColor color_;
    const std::vector<double>* valores_ = nullptr;
    int t_ = 0;
    QString valor_;
    QString detalle_;
    bool seleccionada_ = false;
    std::function<void()> alClic_;
};

// ===== Celda con barra de fondo (como las columnas CPU y Memoria de Windows) =====
class DelegadoBarra : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override;
    static constexpr int RolValor = Qt::UserRole + 10;  // número entre 0 y 100
    static constexpr int RolTexto = Qt::UserRole + 11;  // texto a mostrar
};

// ===== Elemento de tabla que se ordena por número y no por texto =====
class ItemNumerico : public QTableWidgetItem {
public:
    ItemNumerico(double valor, const QString& texto);
    bool operator<(const QTableWidgetItem& otro) const override;
    static constexpr int RolOrden = Qt::UserRole + 12;
};
