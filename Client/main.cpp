#include "clientwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.setWindowIcon(QIcon(":/icon/client_icon.png"));
    w.setWindowTitle("Clokin");
    w.show();
    return a.exec();
}
