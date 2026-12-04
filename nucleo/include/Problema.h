/*
 * Problema.h - Abstracciones base del proyecto.
 *
 *  - Modo:       con o sin mecanismo de sincronización.
 *  - Resultado:  estado final de una ejecución (correcto o inconsistente + métricas).
 *  - Observador: recibe los eventos que generan los hilos (patrón Observer).
 *                La consola los imprime y la interfaz Qt los muestra en pantalla.
 *  - Problema:   clase abstracta. Cada problema concreto hereda de ella e
 *                implementa sus dos versiones (patrón Template Method).
 */
#pragma once

#include <string>
#include <vector>

enum class Modo { SinSincronizacion, ConSincronizacion };

enum class TipoEvento { Info, Exito, Error, Advertencia };

struct Metrica {
    std::string nombre;
    std::string valor;
};

struct Resultado {
    Modo                 modo = Modo::SinSincronizacion;
    bool                 correcto = false;
    std::string          resumen;
    std::vector<Metrica> metricas;
    double               segundos = 0.0;
};

std::string nombreModo(Modo modo);

/* Interfaz para recibir eventos. Sus métodos se llaman desde varios hilos a la
 * vez, así que cada implementación debe ser segura para hilos. */
class Observador {
public:
    virtual ~Observador() = default;
    virtual void evento(const std::string& texto, TipoEvento tipo = TipoEvento::Info) = 0;
    /* Valor que cambia durante la simulación (saldo, stock, monedas...) */
    virtual void valorEnVivo(const std::string& nombre, long long valor)
    {
        (void)nombre;
        (void)valor;
    }
};

/* Observador que descarta todo (para ejecuciones silenciosas) */
class ObservadorNulo : public Observador {
public:
    void evento(const std::string&, TipoEvento) override {}
};

class Problema {
public:
    virtual ~Problema() = default;

    virtual std::string titulo() const = 0;
    virtual std::string mecanismo() const = 0;
    virtual std::string descripcion() const = 0;

    /* Método plantilla: mide el tiempo, ejecuta la versión pedida y reporta el veredicto */
    Resultado ejecutar(Modo modo, Observador& observador);

protected:
    virtual Resultado sinSincronizacion(Observador& observador) = 0;
    virtual Resultado conSincronizacion(Observador& observador) = 0;
};
