#include "problemas/ProblemaBanco.h"
#include "Utilidades.h"

#include <thread>
#include <vector>

/* ------------------- CuentaBancaria ------------------- */
CuentaBancaria::Operacion CuentaBancaria::retirar(long monto, bool sincronizado)
{
    if (sincronizado) {
        /* lock_guard toma el mutex aquí y lo libera al salir del bloque (RAII),
         * incluso si ocurriera una excepción. */
        std::lock_guard<std::mutex> guardia(candado_);
        return seccionCritica(monto);
    }
    return seccionCritica(monto);
}

CuentaBancaria::Operacion CuentaBancaria::seccionCritica(long monto)
{
    /* ----------------- SECCIÓN CRÍTICA ----------------- */
    Operacion op{ false, saldo_, saldo_ };
    if (saldo_ >= monto) {               /* 1) verificar */
        util::dormir(1, 3);              /*    validación con la central y conteo de billetes */
        saldo_     = saldo_ - monto;     /* 2) debitar   */
        op.aprobado = true;
    }
    op.saldoDespues = saldo_;
    return op;
    /* --------------------------------------------------- */
}

/* ------------------- Problema ------------------- */
std::string ProblemaBanco::descripcion() const
{
    return "Una cuenta con S/ 1000 se usa al mismo tiempo desde varios cajeros. Cada retiro "
           "verifica que haya saldo suficiente y luego debita el monto.\n\n"
           "Sin sincronización: varios cajeros verifican el saldo antes de que alguno debite "
           "(check-then-act). Todos ven saldo suficiente, todos entregan dinero y la cuenta queda "
           "en negativo.\n\n"
           "Con mutex: verificar y debitar forman una sección crítica protegida por el mutex de la "
           "cuenta. Solo un cajero entra a la vez; los demás quedan bloqueados (dormidos, sin "
           "consumir CPU) hasta que se libere.";
}

Resultado ProblemaBanco::simular(Observador& obs, bool sincronizado)
{
    CuentaBancaria cuenta("191-00245", kSaldoInicial);
    obs.evento("Cuenta " + cuenta.numero() + ", saldo inicial " + util::dinero(kSaldoInicial) + ". " +
               std::to_string(kCajeros) + " cajeros intentan " + std::to_string(kRetirosPorCajero) +
               " retiros de " + util::dinero(kMonto) + " (demanda total " +
               util::dinero(kCajeros * kRetirosPorCajero * kMonto) + ")");
    obs.valorEnVivo("Saldo", kSaldoInicial);

    std::vector<long>        entregado(kCajeros, 0);
    std::vector<int>         aprobados(kCajeros, 0);
    std::vector<std::thread> cajeros;
    for (int c = 0; c < kCajeros; c++) {
        cajeros.emplace_back([&, c] {
            for (int i = 0; i < kRetirosPorCajero; i++) {
                const auto op = cuenta.retirar(kMonto, sincronizado);
                if (op.aprobado) {
                    aprobados[c]++;
                    entregado[c] += kMonto;
                    obs.evento("Cajero " + std::to_string(c + 1) + ": retiro de " + util::dinero(kMonto) +
                                   " APROBADO (saldo visto " + std::to_string(op.saldoVisto) +
                                   " -> saldo ahora " + std::to_string(op.saldoDespues) + ")",
                               op.saldoDespues < 0 ? TipoEvento::Error : TipoEvento::Info);
                } else {
                    obs.evento("Cajero " + std::to_string(c + 1) + ": retiro rechazado (saldo insuficiente: " +
                               std::to_string(op.saldoVisto) + ")");
                }
                obs.valorEnVivo("Saldo", op.saldoDespues);   /* capturado dentro de la sección crítica */
                util::dormir(0, 1);   /* tiempo hasta la siguiente operación */
            }
        });
    }
    for (auto& h : cajeros)
        h.join();

    long totalEntregado = 0;
    int  totalAprobados = 0;
    for (int c = 0; c < kCajeros; c++) {
        totalEntregado += entregado[c];
        totalAprobados += aprobados[c];
    }

    Resultado r;
    r.correcto = cuenta.saldo() >= 0 && totalEntregado <= kSaldoInicial &&
                 cuenta.saldo() == kSaldoInicial - totalEntregado;
    r.resumen = r.correcto ? "El saldo nunca fue negativo y cuadra con el dinero entregado."
                           : "Se entregaron " + util::dinero(totalEntregado - kSaldoInicial) +
                                 " de más y el saldo quedó en " + util::dinero(cuenta.saldo()) + ".";
    r.metricas = {
        { "Retiros aprobados", std::to_string(totalAprobados) },
        { "Dinero entregado", util::dinero(totalEntregado) + " (máximo posible " + util::dinero(kSaldoInicial) + ")" },
        { "Saldo final", util::dinero(cuenta.saldo()) },
        { "Cuadre (inicial - entregado)", util::dinero(kSaldoInicial - totalEntregado) },
    };
    return r;
}
