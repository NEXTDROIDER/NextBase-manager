#include <QApplication>
#include <QCoreApplication>
#include <QIcon>
#include "../ui/MainWindow.h"
int main(int argc,char* argv[]){QApplication app(argc,argv);QApplication::setApplicationName("NextBase Manager");QApplication::setOrganizationName("NEXTDROIDER");QApplication::setApplicationVersion("0.1.0");QApplication::setStyle("Fusion");app.setWindowIcon(QIcon(":/nextbase.svg"));MainWindow w;w.show();return app.exec();}
