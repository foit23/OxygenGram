#pragma once
#include <QtCore/QLocale>
#include <QtCore/QString>
namespace Oxygen {
inline bool StudioRussian() {
 const auto override=qgetenv("OXYGEN_LANGUAGE").toLower();
 if(override=="ru")return true;
 if(override=="en")return false;
 return QLocale().language()==QLocale::Russian;
}
inline QString L(const char *en,const char *ru) {
 return QString::fromUtf8(StudioRussian()?ru:en);
}
}
