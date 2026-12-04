/*
 * main.cpp - Punto de entrada de la interfaz gráfica (Qt 6 Widgets).
 */
#include "VentanaPrincipal.h"

#include <QApplication>
#include <QStyleFactory>

static const char* kEstilo = R"(
QWidget { font-size: 10pt; }
#menuLateral { background: #1f2a36; color: #dfe6ee; border: none; padding-top: 8px; outline: 0; }
#menuLateral::item { padding: 10px 14px; border-left: 4px solid transparent; }
#menuLateral::item:selected { background: #2e3d4e; color: white; border-left: 4px solid #4fa3ff; }
#menuLateral::item:hover:!selected { background: #263444; }
#tituloProblema { font-size: 16pt; font-weight: bold; color: #1f2a36; }
#chipMecanismo { background: #e3effd; color: #1f5fbf; font-weight: bold; padding: 4px 10px; border-radius: 10px; }
#descripcion { background: #f6f8fa; border: 1px solid #dde3e9; border-radius: 6px; padding: 10px; color: #333; }
#valorVivo { font-size: 14pt; font-weight: bold; color: #1f2a36; }
QGroupBox { font-weight: bold; border: 1px solid #d0d7de; border-radius: 6px; margin-top: 10px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }
QPushButton { padding: 6px 14px; border-radius: 4px; border: 1px solid #b8c2cc; background: #fdfdfd; }
QPushButton:hover { background: #eef3f8; }
QPushButton:disabled { color: #999; background: #f0f0f0; }
#botonSin { background: #fdecea; border-color: #e0a9a5; color: #8e1c1c; font-weight: bold; }
#botonCon { background: #e6f4ea; border-color: #9fcfac; color: #1b5e20; font-weight: bold; }
)";

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setStyleSheet(kEstilo);

    VentanaPrincipal ventana;
    ventana.resize(1280, 820);
    ventana.show();
    return app.exec();
}
