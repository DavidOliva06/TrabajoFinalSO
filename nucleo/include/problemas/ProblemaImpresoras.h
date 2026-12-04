/*
 * PROBLEMA 5: Impresoras - varios usuarios imprimen
 * MECANISMO:  Semáforos (C++20: std::counting_semaphore, std::binary_semaphore)
 *
 * Diseño orientado a objetos:
 *   ColaImpresion (abstracta)  -> interfaz encolar / desencolar + buffer circular.
 *   ColaSinSincronizacion      -> acceso directo, sin control.
 *   ColaConSemaforos           -> productor-consumidor con tres semáforos.
 */
#pragma once

#include "Problema.h"

#include <array>
#include <atomic>
#include <optional>
#include <semaphore>

struct TrabajoImpresion {
    static constexpr int kFin   = -1;   /* señal para que una impresora termine */
    static constexpr int kVacio = -2;   /* casilla sin usar */

    int  id      = kVacio;
    int  usuario = 0;
    int  paginas = 0;
    char documento[40] = {};
};

class ColaImpresion {
public:
    static constexpr int kCapacidad = 5;

    virtual ~ColaImpresion() = default;
    virtual void encolar(const TrabajoImpresion& trabajo) = 0;
    /* Devuelve un trabajo, o nullopt si la cola parece vacía (solo en el modo sin semáforos) */
    virtual std::optional<TrabajoImpresion> desencolar() = 0;

    int ocupacionMaxima() const { return ocupacionMaxima_.load(); }

protected:
    void insertarEnBuffer(const TrabajoImpresion& trabajo, int pausaUs);
    TrabajoImpresion extraerDeBuffer(int pausaUs);

    std::array<TrabajoImpresion, kCapacidad> buffer_{};
    volatile int entrada_ = 0;
    volatile int salida_  = 0;
    volatile int enCola_  = 0;

private:
    std::atomic<int> ocupacionMaxima_{ 0 };   /* instrumentación para medir el resultado */
};

class ColaSinSincronizacion : public ColaImpresion {
public:
    void encolar(const TrabajoImpresion& trabajo) override;
    std::optional<TrabajoImpresion> desencolar() override;
};

class ColaConSemaforos : public ColaImpresion {
public:
    void encolar(const TrabajoImpresion& trabajo) override;
    std::optional<TrabajoImpresion> desencolar() override;

private:
    std::counting_semaphore<kCapacidad> espaciosLibres_{ kCapacidad };   /* huecos disponibles     */
    std::counting_semaphore<kCapacidad> trabajosPendientes_{ 0 };       /* trabajos por imprimir  */
    std::binary_semaphore               mutexCola_{ 1 };                /* exclusión mutua        */
};

class ProblemaImpresoras : public Problema {
public:
    std::string titulo() const override { return "Impresoras: varios usuarios imprimen"; }
    std::string mecanismo() const override { return "Semáforos"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override;
    Resultado conSincronizacion(Observador& obs) override;

private:
    static constexpr int kUsuarios           = 6;
    static constexpr int kTrabajosPorUsuario = 4;
    static constexpr int kImpresoras         = 3;
    static constexpr int kTotalTrabajos      = kUsuarios * kTrabajosPorUsuario;

    Resultado simular(ColaImpresion& cola, bool enviarSenalFin, Observador& obs);
};
