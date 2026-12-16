#include <QApplication>
#include "vista/Tema.h"
#include "vista/VentanaPrincipal.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);  // bucle de eventos de Qt
    Tema::aplicar(app);            // fuente Roboto + hoja de estilo
    VentanaPrincipal ventana;
    ventana.show();
    return app.exec();  // la ventana vive hasta que la cierras 
}

