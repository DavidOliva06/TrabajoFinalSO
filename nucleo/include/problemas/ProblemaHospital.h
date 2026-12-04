/*
 * PROBLEMA 4: Hospitales - actualización de historias clínicas
 * MECANISMO:  Monitor (mutex + variables de condición), lectores-escritores
 *
 * Diseño orientado a objetos:
 *   HistoriaClinica          -> los datos y sus operaciones SIN protección.
 *   MonitorHistoriaClinica   -> hereda de HistoriaClinica y redefine las
 *                               operaciones públicas para que se ejecuten
 *                               dentro del monitor.
 *   La simulación recibe una HistoriaClinica& y no sabe cuál de las dos es
 *   (polimorfismo): el mismo código cliente sirve para ambos modos.
 */
#pragma once

#include "Problema.h"

#include <array>
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>

class HistoriaClinica {
public:
    static constexpr int kMaxEntradas  = 64;
    static constexpr int kLargoEntrada = 128;

    struct Lectura {
        int  entradas;
        int  version;
        bool consistente;   /* versión == número de entradas y ninguna vacía */
    };

    explicit HistoriaClinica(std::string numero);
    virtual ~HistoriaClinica() = default;

    /* Operaciones públicas (se redefinen en el monitor).
     * agregarEntrada devuelve el número de entradas tras escribir. */
    virtual int     agregarEntrada(const std::string& medico, int numero) { return escribir(medico, numero); }
    virtual Lectura consultar() { return leer(); }

    const std::string&       numero() const { return numero_; }
    int                      numEntradas() const { return numEntradas_; }
    int                      version() const { return version_; }
    std::vector<std::string> entradas() const;

protected:
    int     escribir(const std::string& medico, int numero);   /* acceso real a los datos */
    Lectura leer() const;

private:
    std::string  numero_;
    volatile int numEntradas_ = 0;
    volatile int version_     = 0;   /* invariante: version_ == numEntradas_ */
    std::array<std::array<char, kLargoEntrada>, kMaxEntradas> entradas_{};
};

class MonitorHistoriaClinica : public HistoriaClinica {
public:
    using HistoriaClinica::HistoriaClinica;

    int     agregarEntrada(const std::string& medico, int numero) override;
    Lectura consultar() override;

private:
    /* Protocolo lectores-escritores con prioridad a escritores */
    void entrarLectura();
    void salirLectura();
    void entrarEscritura();
    void salirEscritura();

    std::mutex              mutex_;           /* solo un hilo dentro del monitor */
    std::condition_variable puedeLeer_;
    std::condition_variable puedeEscribir_;
    int                     lectoresActivos_     = 0;
    bool                    escritorActivo_      = false;
    int                     escritoresEsperando_ = 0;
};

class ProblemaHospital : public Problema {
public:
    std::string titulo() const override { return "Hospitales: historias clínicas"; }
    std::string mecanismo() const override { return "Monitor"; }
    std::string descripcion() const override;

protected:
    Resultado sinSincronizacion(Observador& obs) override;
    Resultado conSincronizacion(Observador& obs) override;

private:
    static constexpr int kMedicos           = 3;
    static constexpr int kEntradasPorMedico = 5;
    static constexpr int kLectores          = 4;
    static constexpr int kLecturasPorLector = 8;

    Resultado simular(HistoriaClinica& historia, Observador& obs);
};
