cmake_minimum_required(VERSION 3.16)
project(SimuladorMemoria LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)   # Qt genera código para las clases con Q_OBJECT (señales/slots)
set(CMAKE_AUTORCC ON)   # compila recursos (.qrc): íconos SVG de las flechas

find_package(Qt6 REQUIRED COMPONENTS Widgets Svg)

# ---- Modelo: C++ puro, no depende de Qt ----
add_library(modelo STATIC
    src/modelo/Bloque.h
    src/modelo/Proceso.h
    src/modelo/Politicas.h
    src/modelo/Memoria.h        src/modelo/Memoria.cpp
    src/modelo/Planificador.h   src/modelo/Planificador.cpp
    src/modelo/Simulador.h      src/modelo/Simulador.cpp
)
target_include_directories(modelo PUBLIC src)

# ---- Aplicación Qt ----
add_executable(SimuladorMemoria
    src/main.cpp
    src/vista/Tema.h              src/vista/Tema.cpp
    src/vista/Iconos.h            src/vista/Iconos.cpp
    src/vista/Componentes.h       src/vista/Componentes.cpp
    src/vista/Graficos.h          src/vista/Graficos.cpp
    src/vista/Administrador.h     src/vista/Administrador.cpp
    src/vista/VentanaPrincipal.h  src/vista/VentanaPrincipal.cpp
    recursos/recursos.qrc
)
target_link_libraries(SimuladorMemoria PRIVATE modelo Qt6::Widgets Qt6::Svg)

# ---- Pruebas en consola (sin Qt) ----
add_executable(prueba_fase1 src/pruebas/prueba_fase1.cpp)
add_executable(prueba_fase2 src/pruebas/prueba_fase2.cpp)
add_executable(prueba_simulador src/pruebas/prueba_simulador.cpp)
target_link_libraries(prueba_simulador PRIVATE modelo)
