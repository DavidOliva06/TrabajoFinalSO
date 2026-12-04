cmake_minimum_required(VERSION 3.16)

project(SincronizacionSO VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

find_package(Threads REQUIRED)

# ---------------- Núcleo: mecanismos y problemas (C++ estándar, sin Qt) ----------------
add_library(nucleo STATIC
    nucleo/src/Problema.cpp
    nucleo/src/Utilidades.cpp
    nucleo/src/Catalogo.cpp
    nucleo/src/problemas/ProblemaBaseDatos.cpp
    nucleo/src/problemas/ProblemaBanco.cpp
    nucleo/src/problemas/ProblemaVideojuego.cpp
    nucleo/src/problemas/ProblemaHospital.cpp
    nucleo/src/problemas/ProblemaImpresoras.cpp
    nucleo/src/problemas/ProblemaRedes.cpp
    nucleo/include/Problema.h
    nucleo/include/Utilidades.h
    nucleo/include/Catalogo.h
    nucleo/include/mecanismos/SpinLock.h
    nucleo/include/mecanismos/CanalMensajes.h
    nucleo/include/problemas/ProblemaBaseDatos.h
    nucleo/include/problemas/ProblemaBanco.h
    nucleo/include/problemas/ProblemaVideojuego.h
    nucleo/include/problemas/ProblemaHospital.h
    nucleo/include/problemas/ProblemaImpresoras.h
    nucleo/include/problemas/ProblemaRedes.h
)
target_include_directories(nucleo PUBLIC nucleo/include)
target_link_libraries(nucleo PUBLIC Threads::Threads)

# ---------------- Versión de consola ----------------
add_executable(sincronizacion_consola consola/main.cpp)
target_link_libraries(sincronizacion_consola PRIVATE nucleo)

# ---------------- Interfaz gráfica Qt 6 ----------------
find_package(Qt6 COMPONENTS Widgets)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    add_executable(sincronizacion_gui WIN32
        gui/main.cpp
        gui/PuenteObservador.h
        gui/PanelProblema.h
        gui/PanelProblema.cpp
        gui/PanelResumen.h
        gui/PanelResumen.cpp
        gui/VentanaPrincipal.h
        gui/VentanaPrincipal.cpp
    )
    target_link_libraries(sincronizacion_gui PRIVATE nucleo Qt6::Widgets)
else()
    message(WARNING "Qt 6 no encontrado: solo se compilará la versión de consola.")
endif()
