#include "Problema.h"
#include "Utilidades.h"

std::string nombreModo(Modo modo)
{
    return modo == Modo::ConSincronizacion ? "Con sincronización" : "Sin sincronización";
}

Resultado Problema::ejecutar(Modo modo, Observador& observador)
{
    observador.evento("=== " + titulo() + " | " + nombreModo(modo) + " (" + mecanismo() + ") ===",
                      TipoEvento::Advertencia);

    util::Cronometro cronometro;
    Resultado r = (modo == Modo::ConSincronizacion) ? conSincronizacion(observador)
                                                    : sinSincronizacion(observador);
    r.modo     = modo;
    r.segundos = cronometro.segundos();

    observador.evento(std::string(r.correcto ? "[CORRECTO] " : "[INCONSISTENTE] ") + r.resumen,
                      r.correcto ? TipoEvento::Exito : TipoEvento::Error);
    return r;
}
