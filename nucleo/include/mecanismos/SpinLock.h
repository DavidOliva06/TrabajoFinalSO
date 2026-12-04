/*
 * SpinLock.h - Bloqueo activo (spinlock) implementado sobre una operación atómica.
 *
 * Un hilo que encuentra el candado ocupado NO se duerme: se queda girando en
 * un bucle comprobando la variable hasta que se libere (espera activa).
 *
 * Variante "test-and-test-and-set":
 *   1) exchange(true) intenta tomar el candado con una sola instrucción atómica.
 *   2) Si está ocupado, gira leyendo con load() (lectura barata que no invalida
 *      la caché de los demás núcleos) hasta verlo libre, y vuelve a intentar.
 *   Cada cierto número de vueltas cede la CPU con yield(), para no gastar todo
 *   el quantum si el dueño del candado fue expulsado del procesador.
 *
 * Cumple los requisitos de BasicLockable (lock / unlock), así que se puede usar
 * con std::lock_guard<SpinLock> y se libera automáticamente (RAII).
 */
#pragma once

#include <atomic>
#include <thread>

class SpinLock {
public:
    void lock() noexcept
    {
        long long giros = 0;
        while (ocupado_.exchange(true, std::memory_order_acquire)) {
            while (ocupado_.load(std::memory_order_relaxed)) {   /* espera activa */
                ++giros;
                if ((giros & 1023) == 0)
                    std::this_thread::yield();
            }
        }
        if (giros > 0)
            vueltas_.fetch_add(giros, std::memory_order_relaxed);
    }

    bool try_lock() noexcept
    {
        return !ocupado_.load(std::memory_order_relaxed) &&
               !ocupado_.exchange(true, std::memory_order_acquire);
    }

    void unlock() noexcept { ocupado_.store(false, std::memory_order_release); }

    /* Total de vueltas que los hilos dieron esperando (mide la espera activa) */
    long long vueltasDeEspera() const { return vueltas_.load(); }

private:
    std::atomic<bool>      ocupado_{ false };
    std::atomic<long long> vueltas_{ 0 };
};
