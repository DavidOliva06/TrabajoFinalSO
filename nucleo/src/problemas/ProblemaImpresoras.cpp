#include "problemas/ProblemaImpresoras.h"
#include "Utilidades.h"

#include <cstdio>
#include <thread>
#include <vector>

/* ------------------- ColaImpresion (buffer circular) ------------------- */
void ColaImpresion::insertarEnBuffer(const TrabajoImpresion& trabajo, int pausaUs)
{
    const int pos = entrada_;
    util::esperaActiva(pausaUs);
    buffer_[pos] = trabajo;
    entrada_     = (pos + 1) % kCapacidad;
    enCola_      = enCola_ + 1;

    const int ocupacion = enCola_;
    int maximo = ocupacionMaxima_.load();
    while (ocupacion > maximo && !ocupacionMaxima_.compare_exchange_weak(maximo, ocupacion)) {
    }
}

TrabajoImpresion ColaImpresion::extraerDeBuffer(int pausaUs)
{
    const int pos = salida_;
    util::esperaActiva(pausaUs);
    TrabajoImpresion t = buffer_[pos];
    salida_ = (pos + 1) % kCapacidad;
    enCola_ = enCola_ - 1;
    return t;
}

/* ------------------- Sin sincronización ------------------- */
void ColaSinSincronizacion::encolar(const TrabajoImpresion& trabajo)
{
    insertarEnBuffer(trabajo, 300);   /* no espera hueco libre: puede sobrescribir */
}

std::optional<TrabajoImpresion> ColaSinSincronizacion::desencolar()
{
    if (enCola_ <= 0)
        return std::nullopt;
    return extraerDeBuffer(300);
}

/* ------------------- Con semáforos ------------------- */
void ColaConSemaforos::encolar(const TrabajoImpresion& trabajo)
{
    espaciosLibres_.acquire();       /* P(espacios_libres): espera si la cola está llena */
    mutexCola_.acquire();            /* P(mutex): entra a la sección crítica             */
    insertarEnBuffer(trabajo, 300);
    mutexCola_.release();            /* V(mutex)                                         */
    trabajosPendientes_.release();   /* V(trabajos_pendientes): despierta a una impresora */
}

std::optional<TrabajoImpresion> ColaConSemaforos::desencolar()
{
    trabajosPendientes_.acquire();   /* P(trabajos_pendientes): duerme si no hay trabajos */
    mutexCola_.acquire();
    TrabajoImpresion t = extraerDeBuffer(300);
    mutexCola_.release();
    espaciosLibres_.release();       /* V(espacios_libres): libera un hueco */
    return t;
}

/* ------------------- Problema ------------------- */
std::string ProblemaImpresoras::descripcion() const
{
    return "Varios usuarios (productores) envían documentos a una cola de impresión de capacidad "
           "limitada y tres impresoras (consumidores) los toman y los imprimen.\n\n"
           "Sin sincronización: dos usuarios escriben en la misma casilla y un documento sobrescribe "
           "a otro; dos impresoras toman el mismo trabajo y lo imprimen dos veces; la cola se "
           "desborda.\n\n"
           "Con semáforos: espacios_libres (contador) hace esperar al usuario si la cola está llena, "
           "trabajos_pendientes (contador) duerme a la impresora si no hay trabajos y mutex_cola "
           "(binario) da exclusión mutua sobre los índices. acquire() = P / wait, release() = V / signal.";
}

Resultado ProblemaImpresoras::sinSincronizacion(Observador& obs)
{
    ColaSinSincronizacion cola;
    return simular(cola, false, obs);
}

Resultado ProblemaImpresoras::conSincronizacion(Observador& obs)
{
    ColaConSemaforos cola;
    return simular(cola, true, obs);
}

Resultado ProblemaImpresoras::simular(ColaImpresion& cola, bool enviarSenalFin, Observador& obs)
{
    static const char* documentos[] = { "informe.pdf", "tesis.docx", "factura.pdf",
                                        "planos.dwg", "notas.txt", "foto.png" };

    obs.evento(std::to_string(kUsuarios) + " usuarios x " + std::to_string(kTrabajosPorUsuario) + " documentos = " +
               std::to_string(kTotalTrabajos) + " trabajos, " + std::to_string(kImpresoras) +
               " impresoras, cola de capacidad " + std::to_string(ColaImpresion::kCapacidad));

    std::array<std::atomic<int>, kTotalTrabajos> vecesImpreso{};   /* instrumentación */
    std::atomic<bool>                            produccionTerminada{ false };
    std::vector<int>                             impresosPorImpresora(kImpresoras, 0);
    std::atomic<int>                             impresosTotal{ 0 };

    /* Consumidores: impresoras */
    std::vector<std::thread> impresoras;
    for (int i = 0; i < kImpresoras; i++) {
        impresoras.emplace_back([&, i] {
            for (;;) {
                auto t = cola.desencolar();
                if (!t) {   /* cola vacía (solo en modo sin semáforos) */
                    if (produccionTerminada.load())
                        break;
                    std::this_thread::yield();
                    continue;
                }
                if (t->id == TrabajoImpresion::kFin)
                    break;
                if (t->id < 0 || t->id >= kTotalTrabajos)
                    continue;
                obs.evento("Impresora " + std::to_string(i + 1) + " imprime trabajo #" + std::to_string(t->id) +
                           " '" + t->documento + "' de usuario " + std::to_string(t->usuario) + " (" +
                           std::to_string(t->paginas) + " pág.)");
                util::dormir(t->paginas, t->paginas * 2);   /* tiempo de impresión */
                vecesImpreso[t->id].fetch_add(1);
                impresosPorImpresora[i]++;
                obs.valorEnVivo("Documentos impresos", impresosTotal.fetch_add(1) + 1);
            }
        });
    }

    /* Productores: usuarios */
    std::vector<std::thread> usuarios;
    for (int u = 0; u < kUsuarios; u++) {
        usuarios.emplace_back([&, u] {
            for (int k = 0; k < kTrabajosPorUsuario; k++) {
                TrabajoImpresion t;
                t.id      = u * kTrabajosPorUsuario + k;
                t.usuario = u + 1;
                t.paginas = util::aleatorio(1, 5);
                std::snprintf(t.documento, sizeof t.documento, "%s", documentos[util::aleatorio(0, 5)]);
                cola.encolar(t);
                obs.evento("Usuario " + std::to_string(t.usuario) + " envió trabajo #" + std::to_string(t.id) +
                           " '" + t.documento + "'");
                util::dormir(0, 2);
            }
        });
    }
    for (auto& h : usuarios)
        h.join();

    produccionTerminada = true;
    if (enviarSenalFin) {
        for (int i = 0; i < kImpresoras; i++) {
            TrabajoImpresion fin;
            fin.id = TrabajoImpresion::kFin;
            cola.encolar(fin);
        }
    }
    for (auto& h : impresoras)
        h.join();

    int perdidos = 0, duplicados = 0;
    for (auto& v : vecesImpreso) {
        const int n = v.load();
        if (n == 0)
            perdidos++;
        if (n > 1)
            duplicados += n - 1;
    }
    for (int i = 0; i < kImpresoras; i++)
        obs.evento("Impresora " + std::to_string(i + 1) + ": " + std::to_string(impresosPorImpresora[i]) + " trabajos");

    Resultado r;
    r.correcto = perdidos == 0 && duplicados == 0 && cola.ocupacionMaxima() <= ColaImpresion::kCapacidad;
    r.resumen = r.correcto ? "Cada documento se imprimió exactamente una vez y la cola nunca se desbordó."
                           : std::to_string(perdidos) + " documentos nunca se imprimieron y " +
                                 std::to_string(duplicados) + " se imprimieron de más.";
    r.metricas = {
        { "Trabajos enviados", std::to_string(kTotalTrabajos) },
        { "Trabajos perdidos", std::to_string(perdidos) },
        { "Impresiones dobles", std::to_string(duplicados) },
        { "Ocupación máxima de la cola", std::to_string(cola.ocupacionMaxima()) + " (capacidad " +
                                             std::to_string(ColaImpresion::kCapacidad) + ")" },
    };
    return r;
}
