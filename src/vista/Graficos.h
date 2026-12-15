#pragma once
#include <QWidget>
#include <vector>
#include "../modelo/Simulador.h"

// Todos los gráficos reciben un "progreso" entre 0 y 1 que controla la
// transición animada entre el instante anterior y el nuevo:
//   0 = se ve el estado anterior,  1 = se ve el estado nuevo.

// ===== Mapa de memoria en el instante t (barra horizontal a escala) =====
class WidgetMemoria : public QWidget {
public:
    explicit WidgetMemoria(QWidget* parent = nullptr);
    void reiniciar();
    void mostrar(const Instantanea* s, const std::vector<Proceso>* ps, TipoParticion tipo);
    void setProgreso(double p);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* e) override;

private:
    QRectF areaBarra() const;
    qreal xDeDireccion(double direccion) const;
    QRectF rectBloque(const Bloque& b) const;
    const Bloque* bloqueDe(const Instantanea* s, int pid) const;
    QString nombreProceso(int pid) const;

    const Instantanea* anterior_ = nullptr;
    const Instantanea* actual_ = nullptr;
    const std::vector<Proceso>* ps_ = nullptr;
    TipoParticion tipo_ = TipoParticion::Dinamica;
    double progreso_ = 1.0;
};

// ===== Dona: usado / fragmentación interna / libre =====
class WidgetDona : public QWidget {
public:
    explicit WidgetDona(QWidget* parent = nullptr);
    void mostrar(const Instantanea* s);
    void setProgreso(double p);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    double valorVisible(int k) const;
    double desde_[3] = {0, 0, 0};  // U, FI, L al empezar la transición
    double hasta_[3] = {0, 0, 0};  // U, FI, L del instante nuevo
    int S_ = 0;
    double progreso_ = 1.0;
};

// ===== Evolución de %U, %FI y %FE a lo largo del tiempo =====
class WidgetEvolucion : public QWidget {
    Q_OBJECT
public:
    explicit WidgetEvolucion(QWidget* parent = nullptr);
    void setDatos(const std::vector<Instantanea>* datos);
    void setInstante(int t);
    void setProgreso(double p);

signals:
    void instanteElegido(int t);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;

private:
    QRectF areaGrafico() const;
    int instanteEnX(qreal x) const;
    double tiempoVisible() const;
    double valorEn(double t, int campo) const;

    const std::vector<Instantanea>* datos_ = nullptr;
    double tDesde_ = 0;
    double tHasta_ = 0;
    double progreso_ = 1.0;
};

// ===== Diagrama de Gantt de la CPU (una sola fila) =====
class WidgetGantt : public QWidget {
    Q_OBJECT
public:
    explicit WidgetGantt(QWidget* parent = nullptr);
    void setDatos(const std::vector<Instantanea>* datos, const std::vector<Proceso>* ps);
    void setInstante(int t);
    void setProgreso(double p);

signals:
    void instanteElegido(int t);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    struct Tramo {
        int inicio;  // primer instante del tramo
        int fin;     // instante en que termina (exclusivo)
        int idx;     // proceso en CPU (-1 = ociosa)
    };
    QRectF areaBarra() const;
    qreal xDeTiempo(double t) const;
    double tiempoVisible() const;

    const std::vector<Instantanea>* datos_ = nullptr;
    const std::vector<Proceso>* ps_ = nullptr;
    std::vector<Tramo> tramos_;
    int duracion_ = 0;
    double tDesde_ = 0;
    double tHasta_ = 0;
    double progreso_ = 1.0;
};

// ===== Diagrama de estados por proceso =====
class WidgetEstados : public QWidget {
    Q_OBJECT
public:
    explicit WidgetEstados(QWidget* parent = nullptr);
    void setDatos(const std::vector<Instantanea>* datos, const std::vector<Proceso>* ps);
    void setInstante(int t);
    void setProgreso(double p);

signals:
    void instanteElegido(int t);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    qreal anchoCelda() const;
    double tiempoVisible() const;
    static constexpr int ANCHO_ETIQUETA = 70;
    static constexpr int ALTO_FILA = 26;
    static constexpr int ALTO_CABECERA = 22;
    static constexpr int ALTO_LEYENDA = 30;

    const std::vector<Instantanea>* datos_ = nullptr;
    const std::vector<Proceso>* ps_ = nullptr;
    double tDesde_ = 0;
    double tHasta_ = 0;
    double progreso_ = 1.0;
};

// ===== Barras agrupadas para comparar políticas =====
class WidgetBarras : public QWidget {
public:
    struct Serie {
        QString nombre;
        QColor color;
        std::vector<double> valores;
    };
    explicit WidgetBarras(QWidget* parent = nullptr);
    void setDatos(const QStringList& grupos, const std::vector<Serie>& series, const QString& unidad);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QStringList grupos_;
    std::vector<Serie> series_;
    QString unidad_;
};
