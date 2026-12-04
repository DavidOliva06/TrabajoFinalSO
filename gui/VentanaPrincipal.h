/*
 * VentanaPrincipal.h - Ventana con menú lateral: Resumen + un panel por problema.
 */
#pragma once

#include "Problema.h"

#include <QMainWindow>

#include <memory>
#include <vector>

class QListWidget;
class QStackedWidget;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    explicit VentanaPrincipal(QWidget* padre = nullptr);
    ~VentanaPrincipal() override;

private:
    std::vector<std::unique_ptr<Problema>> problemas_;   /* se destruyen después de los paneles */
    QListWidget*    menu_;
    QStackedWidget* paginas_;
};
