#include "problemas/ProblemaHospital.h"
#include "Utilidades.h"

#include <cstdio>
#include <thread>

/* ------------------- HistoriaClinica (sin protección) ------------------- */
HistoriaClinica::HistoriaClinica(std::string numero) : numero_(std::move(numero)) {}

int HistoriaClinica::escribir(const std::string& medico, int numero)
{
    const int pos = numEntradas_;                 /* posición libre */
    util::dormir(1, 3);                           /* el médico redacta la evolución */
    std::snprintf(entradas_[pos].data(), kLargoEntrada,
                  "%s - evolución %d: paciente estable, se ajusta tratamiento", medico.c_str(), numero);
    numEntradas_ = pos + 1;
    util::dormir(0, 1);                           /* registro en el log de auditoría */
    version_ = version_ + 1;
    return pos + 1;
}

HistoriaClinica::Lectura HistoriaClinica::leer() const
{
    const int n = numEntradas_;
    util::dormir(0, 1);                           /* el lector revisa la historia */
    const int v = version_;
    int vacias = 0;
    for (int i = 0; i < n && i < kMaxEntradas; i++)
        if (entradas_[i][0] == '\0')
            vacias++;
    return { n, v, n == v && vacias == 0 };
}

std::vector<std::string> HistoriaClinica::entradas() const
{
    std::vector<std::string> v;
    for (int i = 0; i < numEntradas_ && i < kMaxEntradas; i++)
        v.emplace_back(entradas_[i].data());
    return v;
}

/* ------------------- Monitor ------------------- */
int MonitorHistoriaClinica::agregarEntrada(const std::string& medico, int numero)
{
    entrarEscritura();
    const int entradas = escribir(medico, numero);   /* acceso exclusivo garantizado */
    salirEscritura();
    return entradas;
}

HistoriaClinica::Lectura MonitorHistoriaClinica::consultar()
{
    entrarLectura();
    Lectura l = leer();         /* puede haber varios lectores a la vez */
    salirLectura();
    return l;
}

void MonitorHistoriaClinica::entrarLectura()
{
    std::unique_lock<std::mutex> bloqueo(mutex_);
    /* Un lector espera si hay un escritor activo o escritores esperando (prioridad a escritores) */
    puedeLeer_.wait(bloqueo, [this] { return !escritorActivo_ && escritoresEsperando_ == 0; });
    lectoresActivos_++;
}

void MonitorHistoriaClinica::salirLectura()
{
    std::lock_guard<std::mutex> bloqueo(mutex_);
    if (--lectoresActivos_ == 0)
        puedeEscribir_.notify_one();   /* el último lector deja pasar a un escritor */
}

void MonitorHistoriaClinica::entrarEscritura()
{
    std::unique_lock<std::mutex> bloqueo(mutex_);
    escritoresEsperando_++;
    puedeEscribir_.wait(bloqueo, [this] { return !escritorActivo_ && lectoresActivos_ == 0; });
    escritoresEsperando_--;
    escritorActivo_ = true;
}

void MonitorHistoriaClinica::salirEscritura()
{
    std::lock_guard<std::mutex> bloqueo(mutex_);
    escritorActivo_ = false;
    if (escritoresEsperando_ > 0)
        puedeEscribir_.notify_one();   /* prioridad a otro escritor           */
    else
        puedeLeer_.notify_all();       /* si no hay, entran todos los lectores */
}

/* ------------------- Problema ------------------- */
std::string ProblemaHospital::descripcion() const
{
    return "La historia clínica de un paciente es consultada por muchos servicios (enfermería, "
           "farmacia, laboratorio) y actualizada por pocos (los médicos tratantes). Es el problema "
           "clásico de lectores y escritores.\n\n"
           "Sin sincronización: dos médicos toman la misma posición libre y uno sobrescribe la "
           "evolución del otro, y los lectores ven la historia a mitad de una escritura.\n\n"
           "Con monitor: la clase MonitorHistoriaClinica encapsula la historia y solo permite "
           "accederla mediante sus métodos. Internamente usa un mutex y dos variables de condición "
           "para que varios lectores lean a la vez, un escritor escriba solo y los escritores tengan "
           "prioridad.";
}

Resultado ProblemaHospital::sinSincronizacion(Observador& obs)
{
    HistoriaClinica historia("HC-000731");
    return simular(historia, obs);
}

Resultado ProblemaHospital::conSincronizacion(Observador& obs)
{
    MonitorHistoriaClinica historia("HC-000731");
    return simular(historia, obs);
}

Resultado ProblemaHospital::simular(HistoriaClinica& historia, Observador& obs)
{
    static const char* medicos[kMedicos]   = { "Dr. Medicina Interna", "Dra. Cardiología", "Dr. Neumología" };
    static const char* lectores[kLectores] = { "Enfermería", "Farmacia", "Laboratorio", "Médico de guardia" };
    const int totalEsperado = kMedicos * kEntradasPorMedico;

    obs.evento("Historia " + historia.numero() + ": " + std::to_string(kMedicos) + " médicos escriben " +
               std::to_string(kEntradasPorMedico) + " evoluciones c/u y " + std::to_string(kLectores) +
               " servicios la consultan " + std::to_string(kLecturasPorLector) + " veces c/u");

    std::vector<int>         inconsistentes(kLectores, 0);
    std::vector<std::thread> hilos;
    for (int m = 0; m < kMedicos; m++) {
        hilos.emplace_back([&, m] {
            for (int i = 1; i <= kEntradasPorMedico; i++) {
                const int entradas = historia.agregarEntrada(medicos[m], i);
                obs.evento(std::string("[ESCRITURA] ") + medicos[m] + " registró su evolución " + std::to_string(i));
                obs.valorEnVivo("Entradas registradas", entradas);
                util::dormir(1, 4);
            }
        });
    }
    for (int l = 0; l < kLectores; l++) {
        hilos.emplace_back([&, l] {
            for (int i = 0; i < kLecturasPorLector; i++) {
                const auto lectura = historia.consultar();
                if (!lectura.consistente)
                    inconsistentes[l]++;
                obs.evento(std::string("[LECTURA] ") + lectores[l] + " vio " + std::to_string(lectura.entradas) +
                               " entradas (versión " + std::to_string(lectura.version) + ") -> " +
                               (lectura.consistente ? "consistente" : "INCONSISTENTE"),
                           lectura.consistente ? TipoEvento::Info : TipoEvento::Error);
                util::dormir(1, 3);
            }
        });
    }
    for (auto& h : hilos)
        h.join();

    int totalInconsistentes = 0;
    for (int x : inconsistentes)
        totalInconsistentes += x;

    obs.evento("Contenido final de la historia " + historia.numero() + ":");
    int i = 1;
    for (const auto& e : historia.entradas())
        obs.evento("   " + std::to_string(i++) + ". " + e);

    const int perdidas = totalEsperado - historia.numEntradas();
    Resultado r;
    r.correcto = historia.numEntradas() == totalEsperado && historia.version() == totalEsperado &&
                 totalInconsistentes == 0;
    r.resumen = r.correcto ? "No se perdió ninguna evolución y todas las lecturas fueron consistentes."
                           : "Se perdieron " + std::to_string(perdidas) + " evoluciones médicas y hubo " +
                                 std::to_string(totalInconsistentes) + " lecturas inconsistentes.";
    r.metricas = {
        { "Entradas registradas", std::to_string(historia.numEntradas()) + " (esperadas " + std::to_string(totalEsperado) + ")" },
        { "Versión de la historia", std::to_string(historia.version()) },
        { "Evoluciones perdidas", std::to_string(perdidas) },
        { "Lecturas inconsistentes", std::to_string(totalInconsistentes) + " de " + std::to_string(kLectores * kLecturasPorLector) },
    };
    return r;
}
