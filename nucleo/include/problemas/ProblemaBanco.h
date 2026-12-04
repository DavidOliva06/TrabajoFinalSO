/*
 * PROBLEMA 2: Cuentas bancarias - retiros simultáneos
 * MECANISMO:  Mutex (exclusión mutua) - std::mutex
 */
#pragma once

#include "Problema.h"

#include <mutex>
#include <string>

class CuentaBancaria {
public:
    struct Operacion {
        bool aprobado;
        long saldoVisto;
        long saldoDespues;
    };

    CuentaBancaria(std::string numero, long saldoInicial) : numero_(std::move(numero)), saldo_(saldoInicial) {}

    /* Retiro: verificar saldo >= monto y luego debitar.
     * Si 'sincronizado' es true, ambos pasos se hacen dentro del mutex de la cuenta. */
    Operacion retirar(long monto, bool sincronizado);

    long               saldo() const { return saldo_; }
    const std::string& numero() const { return numero_; }

private:
    Operacion seccionCritica(long monto);

    std::string   numero_;
    volatile long saldo_;
    std::mutex    candado_;   /* un mutex por cuenta */
};

class ProblemaBanco : public Problema {
public:
    std::string titulo() const override { return "Cuentas bancarias: retiros simultáneos"; }
    std::string mecanismo() const override { return "Mutex"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override { return simular(obs, false); }
    Resultado conSincronizacion(Observador& obs) override { return simular(obs, true); }

private:
    static constexpr int  kCajeros          = 6;
    static constexpr int  kRetirosPorCajero = 5;
    static constexpr long kMonto            = 100;
    static constexpr long kSaldoInicial     = 1000;

    Resultado simular(Observador& obs, bool sincronizado);
};
