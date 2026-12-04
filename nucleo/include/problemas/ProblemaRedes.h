/*
 * PROBLEMA 6: Redes - solicitudes simultáneas
 * MECANISMO:  Paso de mensajes (CanalMensajes)
 */
#pragma once

#include "Problema.h"

struct Mensaje {
    enum Tipo { Solicitud, Respuesta, Fin };

    Tipo tipo       = Solicitud;
    int  cliente    = 0;
    int  idGlobal   = -1;
    int  codigo     = 0;    /* código de estado HTTP */
    int  trabajador = 0;
    char recurso[40] = {};
};

class ProblemaRedes : public Problema {
public:
    std::string titulo() const override { return "Redes: solicitudes simultáneas"; }
    std::string mecanismo() const override { return "Paso de mensajes"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override;
    Resultado conSincronizacion(Observador& obs) override;

private:
    static constexpr int kClientes              = 5;
    static constexpr int kSolicitudesPorCliente = 6;
    static constexpr int kTrabajadores          = 3;
    static constexpr int kTotal                 = kClientes * kSolicitudesPorCliente;
    static constexpr int kCapacidadCanal        = 10;

    static Mensaje crearSolicitud(int cliente, int numero);
};
