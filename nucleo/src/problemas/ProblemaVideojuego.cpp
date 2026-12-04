#include "problemas/ProblemaVideojuego.h"
#include "Utilidades.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

/* ------------------- EstadoMundo ------------------- */
int EstadoMundo::recogerMoneda()
{
    const int restantes = monedasEnMapa_;
    if (restantes <= 0)
        return -1;
    util::trabajoCorto(40);                      /* detección de colisión jugador-moneda */
    monedasEnMapa_ = restantes - 1;              /* la moneda desaparece del mapa        */
    puntajeEquipo_ = puntajeEquipo_ + 1;         /* suma al marcador del equipo          */
    return restantes - 1;
}

/* ------------------- Problema ------------------- */
std::string ProblemaVideojuego::descripcion() const
{
    return "En una partida multijugador cada jugador es atendido por un hilo y todos comparten el "
           "estado del mundo: las monedas que quedan en el mapa y el puntaje del equipo. En cada "
           "fotograma un jugador intenta recoger una moneda (sección crítica muy corta que se repite "
           "miles de veces).\n\n"
           "Sin sincronización: dos jugadores recogen la misma moneda a la vez. Ambos suman puntos "
           "(monedas duplicadas) y el marcador del equipo pierde actualizaciones.\n\n"
           "Con spinlock: el hilo que encuentra el candado ocupado no se duerme, gira en un bucle "
           "hasta que se libere. Como la sección crítica dura nanosegundos, girar es más barato que "
           "dormir y despertar el hilo (cambio de contexto). Regla: nunca dormir ni hacer E/S "
           "mientras se tiene un spinlock.";
}

Resultado ProblemaVideojuego::simular(Observador& obs, bool sincronizado)
{
    static const char* nombres[kJugadores] = { "Jugador Rojo", "Jugador Azul", "Jugador Verde",
                                               "Jugador Amarillo" };
    EstadoMundo mundo(kMonedasIniciales);
    SpinLock    candado;

    obs.evento("Mapa con " + std::to_string(kMonedasIniciales) + " monedas, " + std::to_string(kJugadores) +
               " jugadores recogiéndolas en paralelo. Núcleos de CPU: " +
               std::to_string(std::thread::hardware_concurrency()));
    obs.valorEnVivo("Monedas en el mapa", kMonedasIniciales);

    std::vector<int>         recogidas(kJugadores, 0);
    std::atomic<bool>        partidaIniciada{ false };
    std::vector<std::thread> jugadores;
    for (int j = 0; j < kJugadores; j++) {
        jugadores.emplace_back([&, j] {
            while (!partidaIniciada.load())   /* todos los jugadores arrancan a la vez */
                std::this_thread::yield();
            int propias = 0;   /* dato privado del jugador: no necesita candado */
            for (;;) {
                int quedan;
                if (sincronizado) {
                    std::lock_guard<SpinLock> guardia(candado);   /* lock() ... unlock() */
                    quedan = mundo.recogerMoneda();
                } else {
                    quedan = mundo.recogerMoneda();
                }
                if (quedan < 0)
                    break;
                util::trabajoCorto(60);   /* fuera del candado: mover y dibujar al jugador */
                if (++propias % 10000 == 0)
                    obs.valorEnVivo("Monedas en el mapa", quedan);
            }
            recogidas[j] = propias;
            obs.evento(std::string(nombres[j]) + " recogió " + std::to_string(propias) + " monedas");
        });
    }
    partidaIniciada = true;
    for (auto& h : jugadores)
        h.join();

    int suma = 0;
    for (int x : recogidas)
        suma += x;
    obs.valorEnVivo("Monedas en el mapa", mundo.monedasEnMapa());

    Resultado r;
    r.correcto = suma == kMonedasIniciales && mundo.puntajeEquipo() == kMonedasIniciales &&
                 mundo.monedasEnMapa() == 0;
    r.resumen = r.correcto ? "Cada moneda fue recogida por un solo jugador y el puntaje es exacto."
                           : std::to_string(suma - kMonedasIniciales) + " monedas duplicadas y el marcador del "
                                 "equipo quedó en " + std::to_string(mundo.puntajeEquipo()) + " en vez de " +
                                 std::to_string(kMonedasIniciales) + ".";
    r.metricas = {
        { "Monedas recogidas en total", std::to_string(suma) + " (existían " + std::to_string(kMonedasIniciales) + ")" },
        { "Monedas duplicadas", std::to_string(suma - kMonedasIniciales) },
        { "Puntaje del equipo", std::to_string(mundo.puntajeEquipo()) + " (esperado " + std::to_string(kMonedasIniciales) + ")" },
    };
    if (sincronizado)
        r.metricas.push_back({ "Vueltas de espera activa", std::to_string(candado.vueltasDeEspera()) });
    return r;
}
