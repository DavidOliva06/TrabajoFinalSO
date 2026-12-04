/*
 * PanelResumen.h - Ejecuta los seis problemas en ambos modos y muestra una
 * tabla comparativa.
 */
#pragma once

#include "Problema.h"

#include <QWidget>

#include <memory>
#include <vector>

class QLabel;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QThread;

class PanelResumen : public QWidget {
    Q_OBJECT

public:
    PanelResumen(const std::vector<std::unique_ptr<Problema>>& problemas, QWidget* padre = nullptr);
    ~PanelResumen() override;

private:
    void ejecutarTodos();
    void mostrarCelda(int fila, const Resultado& r);

    const std::vector<std::unique_ptr<Problema>>& problemas_;
    QThread*      hilo_ = nullptr;
    QPushButton*  boton_;
    QProgressBar* progreso_;
    QTableWidget* tabla_;
    QLabel*       nota_;
};
