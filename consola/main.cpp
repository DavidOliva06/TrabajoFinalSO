/*
 * Versión de consola (útil para pruebas rápidas).
 *
 *   sincronizacion_consola                    ejecuta los 6 problemas en ambos modos + resumen
 *   sincronizacion_consola <1-6> [sin|con|ambos]
 *   Agregue "-q" al final para ver solo los resultados.
 */
#include "Catalogo.h"

#include <cstring>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

class ObservadorConsola : public Observador {
public:
    explicit ObservadorConsola(bool silencioso) : silencioso_(silencioso) {}

    void evento(const std::string& texto, TipoEvento tipo) override
    {
        (void)tipo;
        const bool encabezadoOVeredicto = texto.rfind("===", 0) == 0 || texto.rfind("[CORRECTO]", 0) == 0 ||
                                          texto.rfind("[INCONSISTENTE]", 0) == 0;
        if (silencioso_ && !encabezadoOVeredicto)
            return;
        std::lock_guard<std::mutex> bloqueo(mutex_);   /* la consola es un recurso compartido */
        std::cout << (texto[0] == '=' ? "\n" : "  ") << texto << '\n';
    }

private:
    bool       silencioso_;
    std::mutex mutex_;
};

/* Rellena con espacios contando caracteres visibles (en UTF-8 una tilde ocupa 2 bytes) */
static std::string rellenar(const std::string& texto, std::size_t ancho)
{
    std::size_t visibles = 0;
    for (unsigned char c : texto)
        if ((c & 0xC0) != 0x80)
            visibles++;
    return texto + std::string(visibles < ancho ? ancho - visibles : 1, ' ');
}

static void imprimirResultado(const Resultado& r)
{
    for (const auto& m : r.metricas)
        std::cout << "    " << rellenar(m.nombre, 32) << m.valor << '\n';
    std::cout << "    Tiempo: " << std::fixed << std::setprecision(3) << r.segundos << " s\n";
}

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   /* para mostrar tildes y ñ en la consola de Windows */
#endif
    auto problemas  = crearProblemas();
    bool silencioso = argc > 1 && std::strcmp(argv[argc - 1], "-q") == 0;
    ObservadorConsola obs(silencioso);

    int n = (argc > 1 && argv[1][0] != '-') ? std::atoi(argv[1]) : 0;
    if (n >= 1 && n <= static_cast<int>(problemas.size())) {
        std::string modo = (argc > 2 && argv[2][0] != '-') ? argv[2] : "ambos";
        if (modo != "con")
            imprimirResultado(problemas[n - 1]->ejecutar(Modo::SinSincronizacion, obs));
        if (modo != "sin")
            imprimirResultado(problemas[n - 1]->ejecutar(Modo::ConSincronizacion, obs));
        return 0;
    }

    std::vector<std::pair<bool, bool>> resumen;
    for (auto& p : problemas) {
        Resultado sin = p->ejecutar(Modo::SinSincronizacion, obs);
        imprimirResultado(sin);
        Resultado con = p->ejecutar(Modo::ConSincronizacion, obs);
        imprimirResultado(con);
        resumen.emplace_back(sin.correcto, con.correcto);
    }

    std::cout << "\n=============================== RESUMEN ===============================\n";
    for (std::size_t i = 0; i < problemas.size(); i++) {
        std::cout << i + 1 << ". " << problemas[i]->titulo() << " [" << problemas[i]->mecanismo() << "]\n"
                  << "     Sin sincronización: " << (resumen[i].first ? "correcto" : "INCONSISTENTE")
                  << "   |   Con sincronización: " << (resumen[i].second ? "correcto" : "INCONSISTENTE") << '\n';
    }
    return 0;
}
