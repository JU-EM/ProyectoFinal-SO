#pragma once
#include <QFrame>
#include <QStyledItemDelegate>
#include <QWidget>

class QLabel;
class QHBoxLayout;
class QVBoxLayout;

// Tarjeta blanca con título (como los paneles de la plantilla)
class Tarjeta : public QFrame {
public:
    explicit Tarjeta(const QString& titulo, QWidget* parent = nullptr);
    QVBoxLayout* contenido() const { return contenido_; }
    QHBoxLayout* cabecera() const { return cabecera_; }  // para poner chips a la derecha del título
private:
    QVBoxLayout* contenido_;
    QHBoxLayout* cabecera_;
};

// Banda oscura superior con triángulos decorativos; las tarjetas KPI la "pisan" por abajo
class BandaEncabezado : public QWidget {
public:
    BandaEncabezado(const QString& titulo, const QString& subtitulo, QWidget* parent = nullptr);
    void setSubtitulo(const QString& s);
    QHBoxLayout* derecha() const { return derecha_; }  // datos pequeños a la derecha
    QHBoxLayout* filaKPI() const { return filaKPI_; }  // tarjetas KPI
    void setSolape(int px) {
        solape_ = px;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QLabel* subtitulo_;
    QHBoxLayout* derecha_;
    QHBoxLayout* filaKPI_;
    int solape_ = 0;
};

// Tarjeta coral de indicador (ORDERS / REVENUE de la plantilla)
class TarjetaKPI : public QWidget {
public:
    enum class Forma { Cubo, Capas, Diamante, Check };
    TarjetaKPI(const QString& titulo, const QString& lateral, Forma forma, QWidget* parent = nullptr);
    void setValor(const QString& valor, const QString& pastilla, const QString& detalle);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QString titulo_, lateral_, valor_ = "—", pastilla_, detalle_;
    Forma forma_;
};

// Pinta el estado del proceso como una "pastilla" de color (columna Status de la plantilla)
class DelegadoEstado : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override;
    QSize sizeHint(const QStyleOptionViewItem& opt, const QModelIndex& idx) const override;
    static constexpr int RolEstado = Qt::UserRole + 1;
};

// Pinta un punto de color + nombre del proceso
class DelegadoProceso : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override;
    static constexpr int RolPid = Qt::UserRole + 2;
};
