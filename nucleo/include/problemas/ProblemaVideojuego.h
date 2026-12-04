/*
 * PROBLEMA 3: Videojuegos - acceso a datos compartidos
 * MECANISMO:  Spinlock (bloqueo activo)
 */
#pragma once

#include "Problema.h"
#include "mecanismos/SpinLock.h"

/* Estado del mundo compartido por todos los jugadores */
class EstadoMundo {
public:
    explicit EstadoMundo(int monedas) : monedasEnMapa_(monedas), puntajeEquipo_(0) {}

    /* Un jugador intenta recoger una moneda. Devuelve las monedas que quedan
     * después de recogerla, o -1 si ya no quedaba ninguna.
     * Es una sección crítica MUY corta (unos pocos nanosegundos). */
    int recogerMoneda();

    int monedasEnMapa() const { return monedasEnMapa_; }
    int puntajeEquipo() const { return puntajeEquipo_; }

private:
    volatile int monedasEnMapa_;
    volatile int puntajeEquipo_;
};

class ProblemaVideojuego : public Problema {
public:
    std::string titulo() const override { return "Videojuegos: acceso a datos compartidos"; }
    std::string mecanismo() const override { return "Spinlock"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override { return simular(obs, false); }
    Resultado conSincronizacion(Observador& obs) override { return simular(obs, true); }

private:
    static constexpr int kJugadores        = 4;
    static constexpr int kMonedasIniciales = 200000;

    Resultado simular(Observador& obs, bool sincronizado);
};
