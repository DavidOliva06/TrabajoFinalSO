#include "PanelProblema.h"

#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>

namespace {
const char* kVerde = "#1b7f3b";
const char* kRojo  = "#c62828";
const char* kAzul  = "#1f5fbf";
}

PanelProblema::PanelProblema(Problema* problema, int numero, QWidget* padre)
    : QWidget(padre), problema_(problema), puente_(this)
{
    auto* raiz = new QVBoxLayout(this);
    raiz->setContentsMargins(18, 14, 18, 14);
    raiz->setSpacing(10);

    /* ---------- Encabezado ---------- */
    auto* titulo = new QLabel(QString("%1. %2").arg(numero).arg(QString::fromStdString(problema->titulo())));
    titulo->setObjectName("tituloProblema");
    auto* chip = new QLabel("Mecanismo: " + QString::fromStdString(problema->mecanismo()));
    chip->setObjectName("chipMecanismo");
    auto* filaTitulo = new QHBoxLayout;
    filaTitulo->addWidget(titulo);
    filaTitulo->addStretch();
    filaTitulo->addWidget(chip);
    raiz->addLayout(filaTitulo);

    auto* descripcion = new QLabel(QString::fromStdString(problema->descripcion()));
    descripcion->setWordWrap(true);
    descripcion->setObjectName("descripcion");
    raiz->addWidget(descripcion);

    /* ---------- Botones ---------- */
    botonSin_     = new QPushButton("Ejecutar SIN sincronización");
    botonCon_     = new QPushButton("Ejecutar CON " + QString::fromStdString(problema->mecanismo()));
    botonAmbos_   = new QPushButton("Comparar ambos");
    botonLimpiar_ = new QPushButton("Limpiar");
    botonSin_->setObjectName("botonSin");
    botonCon_->setObjectName("botonCon");
    auto* filaBotones = new QHBoxLayout;
    filaBotones->addWidget(botonSin_);
    filaBotones->addWidget(botonCon_);
    filaBotones->addWidget(botonAmbos_);
    filaBotones->addStretch();
    filaBotones->addWidget(botonLimpiar_);
    raiz->addLayout(filaBotones);

    connect(botonSin_, &QPushButton::clicked, this, [this] { ejecutar({ Modo::SinSincronizacion }); });
    connect(botonCon_, &QPushButton::clicked, this, [this] { ejecutar({ Modo::ConSincronizacion }); });
    connect(botonAmbos_, &QPushButton::clicked, this,
            [this] { ejecutar({ Modo::SinSincronizacion, Modo::ConSincronizacion }); });
    connect(botonLimpiar_, &QPushButton::clicked, this, &PanelProblema::limpiar);

    /* ---------- Resultados + valores en vivo ---------- */
    auto* zonaResultados = new QWidget;
    auto* filaResultados = new QHBoxLayout(zonaResultados);
    filaResultados->setContentsMargins(0, 0, 0, 0);
    filaResultados->addWidget(crearTarjeta("Sin sincronización", tarjetaSin_), 3);
    filaResultados->addWidget(crearTarjeta("Con " + QString::fromStdString(problema->mecanismo()), tarjetaCon_), 3);

    auto* grupoValores = new QGroupBox("Valores en vivo");
    formValores_ = new QFormLayout(grupoValores);
    sinValores_  = new QLabel("Ejecute una simulación para ver\nlos datos compartidos cambiar.");
    sinValores_->setStyleSheet("color: #777;");
    formValores_->addRow(sinValores_);
    filaResultados->addWidget(grupoValores, 2);

    /* ---------- Registro de eventos ---------- */
    auto* grupoRegistro  = new QGroupBox("Registro de eventos (lo que hace cada hilo)");
    auto* layoutRegistro = new QVBoxLayout(grupoRegistro);
    registro_ = new QPlainTextEdit;
    registro_->setReadOnly(true);
    registro_->setMaximumBlockCount(5000);
    QFont mono("Consolas");
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    registro_->setFont(mono);
    layoutRegistro->addWidget(registro_);

    auto* divisor = new QSplitter(Qt::Vertical);
    divisor->addWidget(zonaResultados);
    divisor->addWidget(grupoRegistro);
    divisor->setStretchFactor(0, 2);
    divisor->setStretchFactor(1, 3);
    divisor->setChildrenCollapsible(false);
    raiz->addWidget(divisor, 1);

    /* Señales del puente: llegan encoladas al hilo de la GUI */
    connect(&puente_, &PuenteObservador::eventoEmitido, this, &PanelProblema::agregarEvento);
    connect(&puente_, &PuenteObservador::valorEmitido, this, &PanelProblema::actualizarValor);
}

PanelProblema::~PanelProblema()
{
    if (hilo_) {      /* si se cierra la ventana durante una simulación, se espera a que termine */
        hilo_->wait();
        delete hilo_;
    }
}

QWidget* PanelProblema::crearTarjeta(const QString& titulo, TarjetaResultado& tarjeta)
{
    auto* grupo  = new QGroupBox(titulo);
    auto* layout = new QVBoxLayout(grupo);

    tarjeta.veredicto = new QLabel("Sin ejecutar");
    tarjeta.veredicto->setObjectName("veredicto");
    tarjeta.veredicto->setWordWrap(true);
    tarjeta.veredicto->setAlignment(Qt::AlignCenter);
    tarjeta.veredicto->setMinimumHeight(48);
    tarjeta.veredicto->setStyleSheet("background:#eceff1; color:#555;");

    tarjeta.metricas = new QTableWidget(0, 2);
    tarjeta.metricas->horizontalHeader()->setVisible(false);
    tarjeta.metricas->verticalHeader()->setVisible(false);
    tarjeta.metricas->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tarjeta.metricas->horizontalHeader()->setStretchLastSection(true);
    tarjeta.metricas->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tarjeta.metricas->setSelectionMode(QAbstractItemView::NoSelection);
    tarjeta.metricas->setShowGrid(false);
    tarjeta.metricas->setAlternatingRowColors(true);
    tarjeta.metricas->setWordWrap(true);
    tarjeta.metricas->setTextElideMode(Qt::ElideNone);

    tarjeta.tiempo = new QLabel;
    tarjeta.tiempo->setStyleSheet("color:#666;");

    layout->addWidget(tarjeta.veredicto);
    layout->addWidget(tarjeta.metricas, 1);
    layout->addWidget(tarjeta.tiempo);
    return grupo;
}

void PanelProblema::ejecutar(const std::vector<Modo>& modos)
{
    if (hilo_)
        return;
    setEjecutando(true);
    for (Modo m : modos) {
        auto& t = (m == Modo::SinSincronizacion) ? tarjetaSin_ : tarjetaCon_;
        t.veredicto->setText("Ejecutando...");
        t.veredicto->setStyleSheet("background:#fff8e1; color:#8d6e00;");
        t.metricas->setRowCount(0);
        t.tiempo->clear();
    }

    /* La simulación corre en un hilo aparte para que la ventana no se congele.
     * Los hilos del problema se crean dentro de este. */
    hilo_ = QThread::create([this, modos] {
        for (Modo m : modos) {
            Resultado r = problema_->ejecutar(m, puente_);
            QMetaObject::invokeMethod(this, [this, r] { mostrarResultado(r); }, Qt::QueuedConnection);
        }
    });
    connect(hilo_, &QThread::finished, this, [this] {
        hilo_->deleteLater();
        hilo_ = nullptr;
        setEjecutando(false);
    });
    hilo_->start();
}

void PanelProblema::mostrarResultado(const Resultado& r)
{
    auto& t = (r.modo == Modo::SinSincronizacion) ? tarjetaSin_ : tarjetaCon_;
    t.veredicto->setText(QString(r.correcto ? "CORRECTO\n" : "INCONSISTENTE\n") + QString::fromStdString(r.resumen));
    t.veredicto->setStyleSheet(QString("background:%1; color:white; font-weight:bold; border-radius:4px; padding:6px;")
                                   .arg(r.correcto ? kVerde : kRojo));
    t.metricas->setRowCount(static_cast<int>(r.metricas.size()));
    for (int i = 0; i < static_cast<int>(r.metricas.size()); i++) {
        t.metricas->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(r.metricas[i].nombre)));
        t.metricas->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(r.metricas[i].valor)));
    }
    t.metricas->resizeRowsToContents();
    t.tiempo->setText(QString("Tiempo de ejecución: %1 s").arg(r.segundos, 0, 'f', 3));
}

void PanelProblema::agregarEvento(const QString& texto, int tipo)
{
    QString color = "#263238";
    QString peso  = "normal";
    switch (static_cast<TipoEvento>(tipo)) {
    case TipoEvento::Exito:       color = kVerde; peso = "bold"; break;
    case TipoEvento::Error:       color = kRojo; break;
    case TipoEvento::Advertencia: color = kAzul; peso = "bold"; break;
    default: break;
    }
    if (texto.startsWith("[INCONSISTENTE]"))
        peso = "bold";
    registro_->appendHtml(QString("<span style='color:%1; font-weight:%2; white-space:pre;'>%3</span>")
                              .arg(color, peso, texto.toHtmlEscaped()));
    registro_->verticalScrollBar()->setValue(registro_->verticalScrollBar()->maximum());
}

void PanelProblema::actualizarValor(const QString& nombre, qlonglong valor)
{
    if (sinValores_) {
        formValores_->removeRow(0);   /* elimina el texto de ayuda */
        sinValores_ = nullptr;
    }
    QLabel* etiqueta = valores_.value(nombre, nullptr);
    if (!etiqueta) {
        etiqueta = new QLabel;
        etiqueta->setObjectName("valorVivo");
        formValores_->addRow(nombre + ":", etiqueta);
        valores_.insert(nombre, etiqueta);
    }
    etiqueta->setText(QLocale().toString(valor));
    etiqueta->setStyleSheet(valor < 0 ? QString("color:%1;").arg(kRojo) : QString());
}

void PanelProblema::limpiar()
{
    registro_->clear();
    for (auto* t : { &tarjetaSin_, &tarjetaCon_ }) {
        t->veredicto->setText("Sin ejecutar");
        t->veredicto->setStyleSheet("background:#eceff1; color:#555;");
        t->metricas->setRowCount(0);
        t->tiempo->clear();
    }
}

void PanelProblema::setEjecutando(bool ejecutando)
{
    for (auto* b : { botonSin_, botonCon_, botonAmbos_, botonLimpiar_ })
        b->setEnabled(!ejecutando);
}
