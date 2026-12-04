/*
 * PROBLEMA 1: Base de datos - actualizaciones simultáneas
 * MECANISMO:  Operaciones atómicas (compare-and-swap)
 */
#pragma once

#include "Problema.h"

#include <atomic>
#include <cstdint>

/* Registro de la tabla productos SIN control de concurrencia.
 * volatile no sincroniza: solo obliga a leer/escribir memoria real en cada
 * acceso, para que la condición de carrera sea observable. */
class RegistroProductoSinProteccion {
public:
    explicit RegistroProductoSinProteccion(int32_t stock) : stock_(stock), version_(0) {}

    /* UPDATE productos SET stock = stock + delta  (leer - calcular - escribir) */
    void actualizarStock(int32_t delta, int pausaUs);

    int32_t  stock() const { return stock_; }
    uint32_t version() const { return version_; }

private:
    volatile int32_t  stock_;
    volatile uint32_t version_;
};

/* Registro con control de concurrencia OPTIMISTA mediante compare-and-swap.
 * Stock y versión se guardan juntos en una palabra atómica de 64 bits:
 *     [ versión (32 bits altos) | stock (32 bits bajos) ]
 * para poder leerlos y actualizarlos con UNA sola instrucción atómica. */
class RegistroProductoAtomico {
public:
    explicit RegistroProductoAtomico(int32_t stock) : dato_(empaquetar(0, stock)) {}

    /* Aplica el UPDATE con CAS. Devuelve cuántos conflictos detectó y reintentó. */
    long actualizarStock(int32_t delta, int pausaUs);

    int32_t  stock() const { return stockDe(dato_.load()); }
    uint32_t version() const { return versionDe(dato_.load()); }
    bool     esLibreDeBloqueos() const { return dato_.is_lock_free(); }

private:
    static uint64_t empaquetar(uint32_t version, int32_t stock)
    {
        return (static_cast<uint64_t>(version) << 32) | static_cast<uint32_t>(stock);
    }
    static int32_t  stockDe(uint64_t d) { return static_cast<int32_t>(static_cast<uint32_t>(d & 0xFFFFFFFFu)); }
    static uint32_t versionDe(uint64_t d) { return static_cast<uint32_t>(d >> 32); }

    std::atomic<uint64_t> dato_;
};

class ProblemaBaseDatos : public Problema {
public:
    std::string titulo() const override { return "Base de datos: actualizaciones simultáneas"; }
    std::string mecanismo() const override { return "Operaciones atómicas"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override;
    Resultado conSincronizacion(Observador& obs) override;

private:
    static constexpr int kConexiones         = 8;
    static constexpr int kVentasPorConexion  = 500;
    static constexpr int kStockInicial       = 10000;
    static constexpr int kPausaTransaccionUs = 20;

    Resultado construirResultado(int32_t stock, uint32_t version, long conflictos, bool conCas) const;
};
