#include "Utilidades.h"

#include <functional>
#include <random>
#include <thread>

namespace util {

static std::mt19937& generador()
{
    thread_local std::mt19937 gen{ std::random_device{}() ^
                                   static_cast<unsigned>(std::hash<std::thread::id>{}(std::this_thread::get_id())) };
    return gen;
}

int aleatorio(int min, int max)
{
    if (max <= min)
        return min;
    std::uniform_int_distribution<int> distribucion(min, max);
    return distribucion(generador());
}

void esperaActiva(int maxMicrosegundos)
{
    const int us = aleatorio(0, maxMicrosegundos);
    const auto fin = std::chrono::steady_clock::now() + std::chrono::microseconds(us);
    while (std::chrono::steady_clock::now() < fin)
        std::this_thread::yield();   /* cede la CPU: favorece que los hilos se intercalen */
}

void dormir(int minMs, int maxMs)
{
    const int ms = aleatorio(minMs, maxMs);
    if (ms > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void trabajoCorto(int iteraciones)
{
    volatile int x = 0;
    for (int i = 0; i < iteraciones; i++)
        x = x + i;
}

std::string dinero(long long monto)
{
    return "S/ " + std::to_string(monto);
}

} // namespace util
