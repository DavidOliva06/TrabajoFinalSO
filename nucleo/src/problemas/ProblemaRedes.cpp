#include "problemas/ProblemaRedes.h"
#include "mecanismos/CanalMensajes.h"
#include "Utilidades.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <memory>
#include <thread>
#include <vector>

std::string ProblemaRedes::descripcion() const
{
    return "Un servidor web atiende solicitudes de varios clientes al mismo tiempo con un grupo de "
           "hilos trabajadores. Cada cliente envía solicitudes HTTP y espera su respuesta.\n\n"
           "Sin sincronización: clientes y trabajadores usan un arreglo compartido con índices "
           "compartidos. Dos clientes escriben en la misma casilla (solicitudes perdidas) y dos "
           "trabajadores atienden la misma solicitud (duplicadas).\n\n"
           "Con paso de mensajes: los hilos no comparten datos, solo se envían copias de mensajes por "
           "canales. Hay un canal común de solicitudes y un buzón de respuestas por cliente. recibir() "
           "bloquea si el canal está vacío y enviar() si está lleno, así que la sincronización queda "
           "implícita en la comunicación.";
}

Mensaje ProblemaRedes::crearSolicitud(int cliente, int numero)
{
    static const char* recursos[] = { "/index.html", "/api/usuarios", "/api/productos",
                                      "/img/logo.png", "/api/pedidos", "/login" };
    Mensaje m;
    m.tipo     = Mensaje::Solicitud;
    m.cliente  = cliente;
    m.idGlobal = cliente * kSolicitudesPorCliente + numero;
    std::snprintf(m.recurso, sizeof m.recurso, "%s", recursos[util::aleatorio(0, 5)]);
    return m;
}

/* ===================== CON PASO DE MENSAJES ===================== */
Resultado ProblemaRedes::conSincronizacion(Observador& obs)
{
    obs.evento("Servidor con " + std::to_string(kTrabajadores) + " trabajadores, " + std::to_string(kClientes) +
               " clientes x " + std::to_string(kSolicitudesPorCliente) + " solicitudes = " + std::to_string(kTotal));

    CanalMensajes<Mensaje> solicitudes(kCapacidadCanal);                 /* canal común */
    std::vector<std::unique_ptr<CanalMensajes<Mensaje>>> buzones;          /* uno por cliente */
    for (int c = 0; c < kClientes; c++)
        buzones.push_back(std::make_unique<CanalMensajes<Mensaje>>(kCapacidadCanal));

    std::vector<int>         atendidas(kTrabajadores, 0);
    std::vector<int>         correctas(kClientes, 0);
    std::atomic<int>         respondidas{ 0 };   /* solo para mostrar el avance en pantalla */
    std::vector<std::thread> trabajadores, clientes;

    for (int w = 0; w < kTrabajadores; w++) {
        trabajadores.emplace_back([&, w] {
            for (;;) {
                Mensaje m = solicitudes.recibir();      /* receive: bloquea si no hay mensajes */
                if (m.tipo == Mensaje::Fin)
                    break;
                util::dormir(1, 3);                     /* procesamiento de la solicitud */
                Mensaje r    = m;
                r.tipo       = Mensaje::Respuesta;
                r.codigo     = 200;
                r.trabajador = w + 1;
                buzones[m.cliente]->enviar(r);          /* send al buzón del cliente */
                atendidas[w]++;
            }
        });
    }
    for (int c = 0; c < kClientes; c++) {
        clientes.emplace_back([&, c] {
            for (int k = 0; k < kSolicitudesPorCliente; k++) {
                const Mensaje m = crearSolicitud(c, k);
                solicitudes.enviar(m);                  /* send */
                const Mensaje r = buzones[c]->recibir(); /* receive: espera su respuesta */
                if (r.idGlobal == m.idGlobal && r.codigo == 200)
                    correctas[c]++;
                obs.evento("Cliente " + std::to_string(c + 1) + ": GET " + r.recurso + " -> " +
                           std::to_string(r.codigo) + " OK (atendido por trabajador " +
                           std::to_string(r.trabajador) + ")");
                obs.valorEnVivo("Respuestas recibidas", respondidas.fetch_add(1) + 1);
                util::dormir(0, 2);
            }
        });
    }
    for (auto& h : clientes)
        h.join();

    /* Apagado ordenado: un mensaje FIN por trabajador */
    for (int w = 0; w < kTrabajadores; w++) {
        Mensaje fin;
        fin.tipo = Mensaje::Fin;
        solicitudes.enviar(fin);
    }
    for (auto& h : trabajadores)
        h.join();

    int totalAtendidas = 0, totalCorrectas = 0;
    for (int w = 0; w < kTrabajadores; w++) {
        obs.evento("Trabajador " + std::to_string(w + 1) + " atendió " + std::to_string(atendidas[w]) + " solicitudes");
        totalAtendidas += atendidas[w];
    }
    for (int x : correctas)
        totalCorrectas += x;

    Resultado r;
    r.correcto = totalAtendidas == kTotal && totalCorrectas == kTotal;
    r.resumen  = r.correcto ? "Cada solicitud fue atendida una sola vez y su respuesta llegó al cliente correcto."
                            : "Hubo solicitudes perdidas o respuestas incorrectas.";
    r.metricas = {
        { "Solicitudes enviadas", std::to_string(kTotal) },
        { "Solicitudes atendidas", std::to_string(totalAtendidas) },
        { "Respuestas correctas", std::to_string(totalCorrectas) },
        { "Perdidas", std::to_string(kTotal - totalCorrectas) },
    };
    return r;
}

/* ============ SIN SINCRONIZACIÓN (buffer compartido) ============ */
namespace {
struct BufferCompartido {
    static constexpr int kCapacidad = 64;
    std::array<Mensaje, kCapacidad> casillas{};
    volatile int escritas = 0;
    volatile int leidas   = 0;
};
} // namespace

Resultado ProblemaRedes::sinSincronizacion(Observador& obs)
{
    obs.evento("Servidor con " + std::to_string(kTrabajadores) + " trabajadores, " + std::to_string(kClientes) +
               " clientes x " + std::to_string(kSolicitudesPorCliente) + " solicitudes = " + std::to_string(kTotal));

    BufferCompartido                     buffer;
    std::array<std::atomic<int>, kTotal> vecesAtendida{};   /* instrumentación */
    std::atomic<bool>                    clientesTerminados{ false };
    std::atomic<int>                     atendidasTotal{ 0 };
    std::vector<std::thread>             trabajadores, clientes;

    for (int w = 0; w < kTrabajadores; w++) {
        trabajadores.emplace_back([&, w] {
            for (;;) {
                if (buffer.leidas < buffer.escritas) {
                    const int pos = buffer.leidas;
                    util::esperaActiva(500);
                    const Mensaje m = buffer.casillas[pos % BufferCompartido::kCapacidad];
                    buffer.leidas   = pos + 1;
                    util::dormir(1, 3);   /* procesamiento */
                    if (m.idGlobal >= 0 && m.idGlobal < kTotal) {
                        vecesAtendida[m.idGlobal].fetch_add(1);
                        obs.evento("Trabajador " + std::to_string(w + 1) + " atendió solicitud #" +
                                   std::to_string(m.idGlobal) + " del cliente " + std::to_string(m.cliente + 1));
                        obs.valorEnVivo("Atenciones realizadas", atendidasTotal.fetch_add(1) + 1);
                    }
                } else if (clientesTerminados.load()) {
                    break;
                } else {
                    std::this_thread::yield();
                }
            }
        });
    }
    for (int c = 0; c < kClientes; c++) {
        clientes.emplace_back([&, c] {
            for (int k = 0; k < kSolicitudesPorCliente; k++) {
                const Mensaje m = crearSolicitud(c, k);
                const int pos   = buffer.escritas;   /* casilla libre */
                util::esperaActiva(500);
                buffer.casillas[pos % BufferCompartido::kCapacidad] = m;
                buffer.escritas = pos + 1;
                obs.evento("Cliente " + std::to_string(c + 1) + " envía solicitud #" + std::to_string(m.idGlobal) +
                           " GET " + m.recurso);
                util::dormir(0, 2);
            }
        });
    }
    for (auto& h : clientes)
        h.join();
    clientesTerminados = true;
    for (auto& h : trabajadores)
        h.join();

    int perdidas = 0, duplicadas = 0;
    for (auto& v : vecesAtendida) {
        const int n = v.load();
        if (n == 0)
            perdidas++;
        if (n > 1)
            duplicadas += n - 1;
    }

    Resultado r;
    r.correcto = perdidas == 0 && duplicadas == 0;
    r.resumen  = r.correcto ? "Todas las solicitudes se atendieron una vez."
                            : std::to_string(perdidas) + " solicitudes nunca se atendieron y " +
                                  std::to_string(duplicadas) + " se atendieron más de una vez.";
    r.metricas = {
        { "Solicitudes enviadas", std::to_string(kTotal) },
        { "Solicitudes perdidas", std::to_string(perdidas) },
        { "Atenciones duplicadas", std::to_string(duplicadas) },
    };
    return r;
}
