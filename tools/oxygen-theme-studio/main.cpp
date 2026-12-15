#include "../../Telegram/SourceFiles/oxygen/theme/theme_studio.h"
#include <QtWidgets/QApplication>
int main(int argc,char **argv) {
 QApplication app(argc,argv);
 Oxygen::ThemeStudio studio;
 studio.resize(520,640);
 studio.show();
 return app.exec();
}
