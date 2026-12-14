#include <QApplication>
#include <QIcon>
#include "YamlStudioWindow.h"
int main(int argc,char* argv[]){QApplication app(argc,argv);QApplication::setApplicationName("NextBase YAML Studio");QApplication::setOrganizationName("NEXTDROIDER");QApplication::setApplicationVersion("0.2.0");QApplication::setStyle("Fusion");app.setWindowIcon(QIcon(":/nextbase.svg"));YamlStudioWindow w;w.show();return app.exec();}
