#include "PanelResumen.h"

#include <QBrush>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>

namespace {
enum Columna { ColNumero, ColProblema, ColMecanismo, ColSin, ColCon, NumColumnas };
}

PanelResumen::PanelResumen(const std::vector<std::unique_ptr<Problema>>& problemas, QWidget* padre)
    : QWidget(padre), problemas_(problemas)
{
    auto* raiz = new QVBoxLayout(this);
    raiz->setContentsMargins(18, 14, 18, 14);
    raiz->setSpacing(10);

    auto* titulo = new QLabel("Mecanismos de sincronización en Sistemas Operativos");
    titulo->setObjectName("tituloProblema");
    raiz->addWidget(titulo);

    auto* intro = new QLabel(
        "Cada problema se ejecuta dos veces: primero SIN sincronización, donde los hilos acceden a los "
        "datos compartidos libremente y aparece la condición de carrera; luego CON su mecanismo, que "
        "garantiza un resultado correcto. Use el menú de la izquierda para ver cada problema en detalle "
        "o ejecute aquí los seis para obtener la tabla comparativa.");
    intro->setWordWrap(true);
    intro->setObjectName("descripcion");
    raiz->addWidget(intro);

    boton_ = new QPushButton("Ejecutar los 6 problemas en ambos modos");
    boton_->setObjectName("botonCon");
    progreso_ = new QProgressBar;
    progreso_->setRange(0, static_cast<int>(problemas_.size()) * 2);
    progreso_->setValue(0);
    progreso_->setFormat("%v de %m ejecuciones");
    auto* fila = new QHBoxLayout;
    fila->addWidget(boton_);
    fila->addWidget(progreso_, 1);
    raiz->addLayout(fila);

    tabla_ = new QTableWidget(static_cast<int>(problemas_.size()), NumColumnas);
    tabla_->setHorizontalHeaderLabels({ "N°", "Problema", "Mecanismo", "Sin sincronización", "Con sincronización" });
    tabla_->verticalHeader()->setVisible(false);
    tabla_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabla_->setSelectionMode(QAbstractItemView::NoSelection);
    tabla_->setWordWrap(true);
    tabla_->horizontalHeader()->setSectionResizeMode(ColNumero, QHeaderView::ResizeToContents);
    tabla_->horizontalHeader()->setSectionResizeMode(ColProblema, QHeaderView::ResizeToContents);
    tabla_->horizontalHeader()->setSectionResizeMode(ColMecanismo, QHeaderView::ResizeToContents);
    tabla_->horizontalHeader()->setSectionResizeMode(ColSin, QHeaderView::Stretch);
    tabla_->horizontalHeader()->setSectionResizeMode(ColCon, QHeaderView::Stretch);
    for (int i = 0; i < static_cast<int>(problemas_.size()); i++) {
        tabla_->setItem(i, ColNumero, new QTableWidgetItem(QString::number(i + 1)));
        tabla_->setItem(i, ColProblema, new QTableWidgetItem(QString::fromStdString(problemas_[i]->titulo())));
        tabla_->setItem(i, ColMecanismo, new QTableWidgetItem(QString::fromStdString(problemas_[i]->mecanismo())));
        tabla_->setItem(i, ColSin, new QTableWidgetItem("-"));
        tabla_->setItem(i, ColCon, new QTableWidgetItem("-"));
    }
    tabla_->resizeRowsToContents();
    raiz->addWidget(tabla_, 1);

    nota_ = new QLabel(
        "Nota: una condición de carrera depende de cómo el planificador del sistema operativo intercale "
        "los hilos, así que en alguna ejecución el modo sin sincronización podría salir correcto por azar. "
        "El modo con sincronización es correcto siempre.");
    nota_->setWordWrap(true);
    nota_->setStyleSheet("color:#666;");
    raiz->addWidget(nota_);

    connect(boton_, &QPushButton::clicked, this, &PanelResumen::ejecutarTodos);
}

PanelResumen::~PanelResumen()
{
    if (hilo_) {
        hilo_->wait();
        delete hilo_;
    }
}

void PanelResumen::ejecutarTodos()
{
    if (hilo_)
        return;
    boton_->setEnabled(false);
    progreso_->setValue(0);
    for (int i = 0; i < tabla_->rowCount(); i++) {
        for (int c : { ColSin, ColCon }) {
            tabla_->item(i, c)->setText("pendiente...");
            tabla_->item(i, c)->setBackground(QBrush());
            tabla_->item(i, c)->setForeground(QBrush(QColor("#777")));
        }
    }

    hilo_ = QThread::create([this] {
        ObservadorNulo silencioso;
        for (int i = 0; i < static_cast<int>(problemas_.size()); i++) {
            for (Modo m : { Modo::SinSincronizacion, Modo::ConSincronizacion }) {
                Resultado r = problemas_[i]->ejecutar(m, silencioso);
                QMetaObject::invokeMethod(this, [this, i, r] { mostrarCelda(i, r); }, Qt::QueuedConnection);
            }
        }
    });
    connect(hilo_, &QThread::finished, this, [this] {
        hilo_->deleteLater();
        hilo_ = nullptr;
        boton_->setEnabled(true);
    });
    hilo_->start();
}

void PanelResumen::mostrarCelda(int fila, const Resultado& r)
{
    const int col = (r.modo == Modo::SinSincronizacion) ? ColSin : ColCon;
    auto* item = tabla_->item(fila, col);
    item->setText(QString(r.correcto ? "CORRECTO: " : "INCONSISTENTE: ") + QString::fromStdString(r.resumen));
    item->setBackground(QColor(r.correcto ? "#e8f5e9" : "#ffebee"));
    item->setForeground(QColor(r.correcto ? "#1b5e20" : "#b71c1c"));
    tabla_->resizeRowToContents(fila);
    progreso_->setValue(progreso_->value() + 1);
}
