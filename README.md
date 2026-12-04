# Mecanismos de sincronización en Sistemas Operativos

Aplicación en **C++20 con interfaz gráfica Qt 6** que implementa seis mecanismos de sincronización, cada uno aplicado a un problema real de concurrencia. Cada problema se ejecuta en dos modos:

- **Sin sincronización:** los hilos acceden libremente a los datos compartidos y aparece la condición de carrera (datos perdidos, duplicados o inconsistentes).
- **Con sincronización:** el mecanismo garantiza un resultado correcto en todas las ejecuciones.

![Resumen](docs/capturas/resumen.png)

| N° | Problema | Mecanismo | Primitivas usadas |
|----|----------|-----------|-------------------|
| 1 | Base de datos: actualizaciones simultáneas | Operaciones atómicas | `std::atomic<uint64_t>`, `compare_exchange_strong`, `fetch_add` |
| 2 | Cuentas bancarias: retiros simultáneos | Mutex | `std::mutex`, `std::lock_guard` |
| 3 | Videojuegos: acceso a datos compartidos | Spinlock | Clase `SpinLock` propia sobre `std::atomic<bool>` (test-and-test-and-set) |
| 4 | Hospitales: historias clínicas | Monitor | Clase `MonitorHistoriaClinica`: `std::mutex` + `std::condition_variable` |
| 5 | Impresoras: varios usuarios imprimen | Semáforos | `std::counting_semaphore`, `std::binary_semaphore` |
| 6 | Redes: solicitudes simultáneas | Paso de mensajes | Clase plantilla `CanalMensajes<T>` (enviar / recibir bloqueantes) |

## Diseño orientado a objetos

- **`Problema` (clase abstracta):** define `titulo()`, `mecanismo()` y `descripcion()`, y el método plantilla `ejecutar(modo)`, que llama a `sinSincronizacion()` o `conSincronizacion()`. Cada problema es una subclase (**herencia + polimorfismo**, patrón *Template Method*).
- **`Observador` (interfaz):** los hilos informan sus eventos a través de él (patrón *Observer*). La consola lo implementa imprimiendo y la GUI con `PuenteObservador`, que emite señales Qt.
- **`crearProblemas()`:** crea los seis problemas (patrón *Factory*).
- **Clases de dominio que encapsulan el recurso compartido y su mecanismo:** `RegistroProductoAtomico`, `CuentaBancaria`, `EstadoMundo` + `SpinLock`, `HistoriaClinica` / `MonitorHistoriaClinica`, `ColaImpresion` / `ColaConSemaforos`, `CanalMensajes<T>`.
- **RAII:** `std::lock_guard` y `std::unique_lock` liberan los candados automáticamente.

## Requisitos

- **Qt 6** (probado con 6.4 en adelante) con el componente Widgets.
- Compilador con **C++20**: MinGW 11+ (incluido en el instalador de Qt) o MSVC 2019 16.10+ / 2022.
- **CMake 3.16+** (incluido en el instalador de Qt).

## Compilar en Windows con Qt Creator

1. Abrir Qt Creator → **Archivo → Abrir archivo o proyecto** → seleccionar `CMakeLists.txt`.
2. Elegir el kit **Desktop Qt 6.x MinGW 64-bit** (o MSVC) → **Configurar proyecto**.
3. En el selector de ejecución (abajo a la izquierda) elegir **sincronizacion_gui**.
4. **Ejecutar** (Ctrl+R).

Para entregar el `.exe` con sus DLL de Qt, desde la terminal de Qt ("Qt 6.x for Desktop"):

```bat
windeployqt ruta\al\build\sincronizacion_gui.exe
```

## Compilar desde la terminal (Windows, Linux o macOS)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/sincronizacion_gui            # interfaz gráfica
./build/sincronizacion_consola        # los 6 problemas en consola + resumen
./build/sincronizacion_consola 2 ambos
./build/sincronizacion_consola -q     # solo resultados
```

En Windows, si CMake no encuentra Qt, agregue `-DCMAKE_PREFIX_PATH=C:/Qt/6.x.x/mingw_64`.

## Estructura

```
.
├── CMakeLists.txt
├── nucleo/                         lógica en C++ estándar (sin Qt)
│   ├── include/
│   │   ├── Problema.h              Modo, Resultado, Observador, Problema (abstracta)
│   │   ├── Catalogo.h              fábrica de problemas
│   │   ├── Utilidades.h            pausas, aleatorios, cronómetro
│   │   ├── mecanismos/
│   │   │   ├── SpinLock.h
│   │   │   └── CanalMensajes.h
│   │   └── problemas/              un .h por problema
│   └── src/                        implementaciones
├── consola/main.cpp                versión de consola
├── gui/                            interfaz Qt 6
│   ├── main.cpp
│   ├── VentanaPrincipal.h/.cpp     menú lateral + páginas
│   ├── PanelResumen.h/.cpp         tabla comparativa de los 6 problemas
│   ├── PanelProblema.h/.cpp        detalle de un problema
│   └── PuenteObservador.h          hilos → señales Qt
└── docs/capturas/
```

## Verificación

- Los seis modos con sincronización se ejecutaron 300 veces sin ningún resultado incorrecto ni bloqueo.
- Los modos con sincronización se analizaron con **ThreadSanitizer**: 0 condiciones de carrera.
- En una ejecución concreta, el modo sin sincronización puede salir correcto por azar (depende de cómo el planificador intercale los hilos); el modo con sincronización es correcto siempre.

## Integrantes

| Nombre | Código |
|--------|--------|
| Oliva Valdivia David Alexander       |    20242339    |

Curso: Sistemas Operativos - Universidad Nacional de San Agustín de Arequipa
