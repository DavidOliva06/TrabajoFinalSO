/*
 * PuenteObservador.h - Conecta los hilos de la simulación con la interfaz Qt.
 *
 * Los widgets de Qt solo pueden modificarse desde el hilo principal (hilo de
 * la GUI). Los hilos de la simulación no tocan la interfaz: llaman a este
 * observador, que EMITE señales. Como el receptor vive en otro hilo, Qt no
 * ejecuta el slot directamente: encola un evento en la cola de eventos del
 * hilo principal (conexión "queued"), que lo procesa cuando le toca.
 * Es decir, la GUI se sincroniza con los hilos mediante paso de mensajes.
 */
#pragma once

#include "Problema.h"

#include <QObject>
#include <QString>

class PuenteObservador : public QObject, public Observador {
    Q_OBJECT

public:
    explicit PuenteObservador(QObject* padre = nullptr) : QObject(padre) {}

    void evento(const std::string& texto, TipoEvento tipo) override
    {
        emit eventoEmitido(QString::fromStdString(texto), static_cast<int>(tipo));
    }

    void valorEnVivo(const std::string& nombre, long long valor) override
    {
        emit valorEmitido(QString::fromStdString(nombre), valor);
    }

signals:
    void eventoEmitido(const QString& texto, int tipo);
    void valorEmitido(const QString& nombre, qlonglong valor);
};
