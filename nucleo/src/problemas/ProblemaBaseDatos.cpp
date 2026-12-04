#include "problemas/ProblemaBaseDatos.h"
#include "Utilidades.h"

#include <thread>
#include <vector>

/* ------------------- Registro sin protección ------------------- */
void RegistroProductoSinProteccion::actualizarStock(int32_t delta, int pausaUs)
{
    int32_t  stock   = stock_;      /* SELECT stock, version FROM productos ... */
    uint32_t version = version_;
    util::esperaActiva(pausaUs);    /* lógica de la transacción                 */
    stock_   = stock + delta;       /* UPDATE ... (puede pisar otra escritura)   */
    version_ = version + 1;
}

/* ------------------- Registro con CAS ------------------- */
long RegistroProductoAtomico::actualizarStock(int32_t delta, int pausaUs)
{
    long     conflictos = 0;
    uint64_t leido      = dato_.load();   /* SELECT stock, version */
    for (;;) {
        util::esperaActiva(pausaUs);
        const uint64_t nuevo = empaquetar(versionDe(leido) + 1, stockDe(leido) + delta);

        /* UPDATE ... SET stock = stock + delta, version = version + 1
         *        WHERE version = <versión leída>
         * compare_exchange_strong escribe 'nuevo' SOLO si el registro todavía vale
         * 'leido'. Si otra conexión lo cambió, falla y deja en 'leido' el valor actual. */
        if (dato_.compare_exchange_strong(leido, nuevo))
            return conflictos;   /* COMMIT */
        ++conflictos;            /* conflicto detectado: se reintenta con el valor nuevo */
    }
}

/* ------------------- Problema ------------------- */
std::string ProblemaBaseDatos::descripcion() const
{
    return "Varias conexiones ejecutan al mismo tiempo UPDATE productos SET stock = stock - 1 "
           "sobre el mismo registro. Cada actualización es un ciclo leer-calcular-escribir.\n\n"
           "Sin sincronización: dos conexiones leen el mismo stock y ambas escriben el mismo "
           "valor, así que una venta se pierde (lost update).\n\n"
           "Con operaciones atómicas: el registro guarda stock y versión en una palabra de 64 bits. "
           "Cada conexión confirma su cambio con compare-and-swap, que solo escribe si nadie modificó "
           "el registro desde que lo leyó. Si hubo un cambio, detecta el conflicto y reintenta "
           "(control de concurrencia optimista, sin bloqueos).";
}

Resultado ProblemaBaseDatos::sinSincronizacion(Observador& obs)
{
    obs.evento(std::to_string(kConexiones) + " conexiones x " + std::to_string(kVentasPorConexion) +
               " ventas sobre el producto id=101, stock inicial " + std::to_string(kStockInicial));

    RegistroProductoSinProteccion registro(kStockInicial);
    std::vector<std::thread> conexiones;
    for (int c = 0; c < kConexiones; c++) {
        conexiones.emplace_back([&registro, &obs, c] {
            for (int i = 1; i <= kVentasPorConexion; i++) {
                registro.actualizarStock(-1, kPausaTransaccionUs);
                if (c == 0 && i % 50 == 0)
                    obs.valorEnVivo("Stock", registro.stock());
            }
            obs.evento("Conexión " + std::to_string(c + 1) + " terminó sus " +
                       std::to_string(kVentasPorConexion) + " UPDATE");
        });
    }
    for (auto& h : conexiones)
        h.join();

    obs.valorEnVivo("Stock", registro.stock());
    return construirResultado(registro.stock(), registro.version(), 0, false);
}

Resultado ProblemaBaseDatos::conSincronizacion(Observador& obs)
{
    RegistroProductoAtomico registro(kStockInicial);
    obs.evento(std::to_string(kConexiones) + " conexiones x " + std::to_string(kVentasPorConexion) +
               " ventas sobre el producto id=101, stock inicial " + std::to_string(kStockInicial));
    obs.evento(std::string("CAS de 64 bits libre de bloqueos en este procesador: ") +
               (registro.esLibreDeBloqueos() ? "sí" : "no"));

    std::atomic<int>         confirmadas{ 0 };
    std::vector<long>        conflictos(kConexiones, 0);
    std::vector<std::thread> conexiones;
    for (int c = 0; c < kConexiones; c++) {
        conexiones.emplace_back([&, c] {
            for (int i = 1; i <= kVentasPorConexion; i++) {
                conflictos[c] += registro.actualizarStock(-1, kPausaTransaccionUs);
                confirmadas.fetch_add(1);   /* contador atómico de transacciones */
                if (c == 0 && i % 50 == 0)
                    obs.valorEnVivo("Stock", registro.stock());
            }
            obs.evento("Conexión " + std::to_string(c + 1) + ": " + std::to_string(kVentasPorConexion) +
                       " ventas confirmadas, " + std::to_string(conflictos[c]) +
                       " conflictos detectados y reintentados");
        });
    }
    for (auto& h : conexiones)
        h.join();

    long total = 0;
    for (long x : conflictos)
        total += x;
    obs.evento("Transacciones confirmadas (fetch_add): " + std::to_string(confirmadas.load()));
    obs.valorEnVivo("Stock", registro.stock());
    return construirResultado(registro.stock(), registro.version(), total, true);
}

Resultado ProblemaBaseDatos::construirResultado(int32_t stock, uint32_t version, long conflictos,
                                                bool conCas) const
{
    const int totalVentas   = kConexiones * kVentasPorConexion;
    const int stockEsperado = kStockInicial - totalVentas;
    const int perdidas      = stock - stockEsperado;

    Resultado r;
    r.correcto = (stock == stockEsperado) && (static_cast<int>(version) == totalVentas);
    r.resumen  = r.correcto ? "Todas las actualizaciones se registraron, ninguna se perdió."
                            : "Se perdieron " + std::to_string(perdidas) +
                                  " actualizaciones: el inventario no coincide con las ventas.";
    r.metricas = {
        { "Stock final", std::to_string(stock) + " (esperado " + std::to_string(stockEsperado) + ")" },
        { "Versión final", std::to_string(version) + " (esperada " + std::to_string(totalVentas) + ")" },
        { "Ventas perdidas", std::to_string(perdidas) },
    };
    if (conCas)
        r.metricas.push_back({ "Conflictos detectados por CAS", std::to_string(conflictos) });
    return r;
}
