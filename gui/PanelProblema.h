/*
 * PanelProblema.h - Pantalla de un problema: descripción, botones de
 * ejecución, resultados de ambos modos, valores en vivo y registro de eventos.
 */
#pragma once

#include "Problema.h"
#include "PuenteObservador.h"

#include <QMap>
#include <QWidget>

#include <vector>

class QFormLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QThread;

class PanelProblema : public QWidget {
    Q_OBJECT

public:
    PanelProblema(Problema* problema, int numero, QWidget* padre = nullptr);
    ~PanelProblema() override;

    bool estaEjecutando() const { return hilo_ != nullptr; }

private slots:
    void agregarEvento(const QString& texto, int tipo);
    void actualizarValor(const QString& nombre, qlonglong valor);

private:
    struct TarjetaResultado {
        QLabel*       veredicto;
        QTableWidget* metricas;
        QLabel*       tiempo;
    };

    QWidget* crearTarjeta(const QString& titulo, TarjetaResultado& tarjeta);
    void     ejecutar(const std::vector<Modo>& modos);
    void     mostrarResultado(const Resultado& r);
    void     limpiar();
    void     setEjecutando(bool ejecutando);

    Problema*        problema_;
    PuenteObservador puente_;
    QThread*         hilo_ = nullptr;

    QPushButton*      botonSin_;
    QPushButton*      botonCon_;
    QPushButton*      botonAmbos_;
    QPushButton*      botonLimpiar_;
    TarjetaResultado  tarjetaSin_{};
    TarjetaResultado  tarjetaCon_{};
    QFormLayout*      formValores_;
    QMap<QString, QLabel*> valores_;
    QLabel*           sinValores_;
    QPlainTextEdit*   registro_;
};
