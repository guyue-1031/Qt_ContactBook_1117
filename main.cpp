#include <QApplication>
#include "mywidget.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MyWidget w;
    w.setWindowTitle("Qt 通訊錄 (Widget)");
    w.resize(800, 520);
    w.show();
    return a.exec();
}
