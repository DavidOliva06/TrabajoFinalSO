/*
 * CanalMensajes.h - Canal de comunicación por paso de mensajes.
 *
 * Modela una cola de mensajes del sistema operativo (como mq_send/mq_receive
 * en POSIX o las colas de mensajes de Windows):
 *   - enviar():  deposita una COPIA del mensaje; bloquea si el canal está lleno.
 *   - recibir(): extrae el mensaje más antiguo; bloquea si está vacío.
 *   - Cada mensaje se entrega a un solo receptor y en orden FIFO.
 *
 * Los hilos que se comunican por el canal no comparten ninguna otra variable:
 * toda la coordinación queda dentro del canal, igual que en el núcleo del SO
 * la cola de mensajes es la única estructura compartida entre procesos.
 */
#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>

template <typename T>
class CanalMensajes {
public:
    explicit CanalMensajes(std::size_t capacidad) : capacidad_(capacidad) {}

    CanalMensajes(const CanalMensajes&)            = delete;
    CanalMensajes& operator=(const CanalMensajes&) = delete;

    void enviar(T mensaje)
    {
        std::unique_lock<std::mutex> bloqueo(mutex_);
        noLleno_.wait(bloqueo, [this] { return cola_.size() < capacidad_; });
        cola_.push_back(std::move(mensaje));
        noVacio_.notify_one();
    }

    T recibir()
    {
        std::unique_lock<std::mutex> bloqueo(mutex_);
        noVacio_.wait(bloqueo, [this] { return !cola_.empty(); });
        T mensaje = std::move(cola_.front());
        cola_.pop_front();
        noLleno_.notify_one();
        return mensaje;
    }

    std::size_t pendientes() const
    {
        std::lock_guard<std::mutex> bloqueo(mutex_);
        return cola_.size();
    }

private:
    const std::size_t       capacidad_;
    std::deque<T>           cola_;
    mutable std::mutex      mutex_;
    std::condition_variable noVacio_;
    std::condition_variable noLleno_;
};
