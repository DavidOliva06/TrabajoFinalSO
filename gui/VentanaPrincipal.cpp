#include "VentanaPrincipal.h"

#include "Catalogo.h"
#include "PanelProblema.h"
#include "PanelResumen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QStatusBar>

#include <thread>

VentanaPrincipal::VentanaPrincipal(QWidget* padre) : QMainWindow(padre), problemas_(crearProblemas())
{
    setWindowTitle("Mecanismos de sincronización - Sistemas Operativos");

    auto* central = new QWidget;
    auto* layout  = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    menu_ = new QListWidget;
    menu_->setObjectName("menuLateral");
    menu_->setFixedWidth(260);
    paginas_ = new QStackedWidget;

    menu_->addItem("Resumen general\nLos 6 problemas");
    paginas_->addWidget(new PanelResumen(problemas_));

    for (int i = 0; i < static_cast<int>(problemas_.size()); i++) {
        auto& p = problemas_[i];
        menu_->addItem(QString("%1. %2\n%3").arg(i + 1)
                           .arg(QString::fromStdString(p->titulo()).section(':', 0, 0),
                                QString::fromStdString(p->mecanismo())));
        paginas_->addWidget(new PanelProblema(p.get(), i + 1));
    }

    connect(menu_, &QListWidget::currentRowChanged, paginas_, &QStackedWidget::setCurrentIndex);
    menu_->setCurrentRow(0);

    layout->addWidget(menu_);
    layout->addWidget(paginas_, 1);
    setCentralWidget(central);

    statusBar()->showMessage(QString("C++20 + Qt %1   |   Hilos de hardware disponibles: %2")
                                 .arg(QT_VERSION_STR)
                                 .arg(std::thread::hardware_concurrency()));
}

VentanaPrincipal::~VentanaPrincipal()
{
    /* Los paneles esperan a sus hilos en su destructor; se eliminan antes que los problemas */
    delete takeCentralWidget();
}
