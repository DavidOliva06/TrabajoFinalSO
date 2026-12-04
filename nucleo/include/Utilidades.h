/*
 * Utilidades.h - Funciones auxiliares portables (Windows, Linux, macOS).
 */
#pragma once

#include <chrono>
#include <string>

namespace util {

/* Entero aleatorio en [min, max]. Cada hilo tiene su propio generador. */
int aleatorio(int min, int max);

/* Espera activa de 0 a maxMicrosegundos. Se usa para pausas de microsegundos
 * porque en Windows sleep_for tiene una resolución de ~1-15 ms. */
void esperaActiva(int maxMicrosegundos);

/* Duerme el hilo entre minMs y maxMs milisegundos. */
void dormir(int minMs, int maxMs);

/* Trabajo de CPU muy breve, sin dormir (para secciones críticas cortas). */
void trabajoCorto(int iteraciones);

std::string dinero(long long monto);   /* "S/ 1000" */

class Cronometro {
public:
    Cronometro() : inicio_(std::chrono::steady_clock::now()) {}
    double segundos() const
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio_).count();
    }

private:
    std::chrono::steady_clock::time_point inicio_;
};

} // namespace util
