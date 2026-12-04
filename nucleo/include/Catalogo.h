/*
 * Catalogo.h - Crea las instancias de los seis problemas (patrón Factory).
 */
#pragma once

#include "Problema.h"

#include <memory>
#include <vector>

std::vector<std::unique_ptr<Problema>> crearProblemas();
