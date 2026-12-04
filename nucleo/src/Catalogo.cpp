#include "Catalogo.h"
#include "problemas/ProblemaBanco.h"
#include "problemas/ProblemaBaseDatos.h"
#include "problemas/ProblemaHospital.h"
#include "problemas/ProblemaImpresoras.h"
#include "problemas/ProblemaRedes.h"
#include "problemas/ProblemaVideojuego.h"

std::vector<std::unique_ptr<Problema>> crearProblemas()
{
    std::vector<std::unique_ptr<Problema>> lista;
    lista.push_back(std::make_unique<ProblemaBaseDatos>());
    lista.push_back(std::make_unique<ProblemaBanco>());
    lista.push_back(std::make_unique<ProblemaVideojuego>());
    lista.push_back(std::make_unique<ProblemaHospital>());
    lista.push_back(std::make_unique<ProblemaImpresoras>());
    lista.push_back(std::make_unique<ProblemaRedes>());
    return lista;
}
