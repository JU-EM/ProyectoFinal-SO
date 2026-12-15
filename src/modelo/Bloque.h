#pragma once

// Un bloque de memoria: partición (fija) o segmento (dinámica)
struct Bloque {
    int inicio = 0;    // d_i : dirección base en KB
    int tamanio = 0;   // s_i : tamaño del bloque
    int pid = -1;      // proceso que lo ocupa; -1 = libre
    int tamUsado = 0;  // m_j del proceso dentro; 0 si está libre

    bool estaLibre() const { return pid == -1; }

    int fin() const { return inicio + tamanio; }  // d_i + s_i

    // s_i - m_j(i) ; 0 si está libre
    int fragInterna() const { return estaLibre() ? 0 : tamanio - tamUsado; }
};
