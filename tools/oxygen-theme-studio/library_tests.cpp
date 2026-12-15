#include "../../Telegram/SourceFiles/oxygen/theme/theme_library.h"
#include "../../Telegram/SourceFiles/oxygen/theme/studio_locale.h"
#include <QtWidgets/QApplication>
#include <QtCore/QTemporaryDir>
int main(int argc,char **argv){
 QApplication app(argc,argv);
 using namespace Oxygen;
 auto old=ThemeConfig().toJson();
 old.insert(QStringLiteral("version"),1);
 old.remove(QStringLiteral("fontSize"));
 const auto legacy=ThemeConfig::fromJson(old);
 if(!legacy||legacy->fontSize!=14||legacy->incoming.isValid())return 1;
 ThemeBundle b;b.config=ThemeConfig::preset(VisualStyle::LiquidGlass);
 b.config.fontSize=20;b.config.fontFamily=2;b.config.avatarSize=64;
 b.config.spacing=24;b.config.border=2;b.config.shadow=5;
 b.config.incoming=QColor(QStringLiteral("#122a36"));
 auto decoded=ThemeConfig::fromJson(b.config.toJson());
 if(!decoded||decoded->fontSize!=20||decoded->fontFamily!=2||decoded->incoming!=b.config.incoming||decoded->border!=2)return 2;
 auto invalid=b.config.toJson();invalid.insert(QStringLiteral("avatarSize"),65);
 if(ThemeConfig::fromJson(invalid))return 3;
 QTemporaryDir tmp;if(!tmp.isValid())return 4;
 ThemeLibrary library(tmp.path());
 b.chat=QImage(32,32,QImage::Format_RGB32);b.chat.fill(Qt::red);
 auto id=library.saveNew(QStringLiteral("First"),b);
 if(!id||library.entries().size()!=1||library.thumbnail(*id).size()!=QSize(160,96))return 5;
 const auto loaded=library.load(*id);
 if(!loaded||loaded->config.fontSize!=20||loaded->chat.pixelColor(0,0)!=QColor(Qt::red))return 6;
 auto copy=library.saveNew(QStringLiteral("Copy"),*loaded);
 if(!copy||*copy==*id||!library.toggleFavorite(*copy))return 7;
 ThemeLibrary restarted(tmp.path());const auto list=restarted.entries();
 if(list.size()!=2||!list[1].favorite||list[0].favorite)return 8;
 if(restarted.load(QStringLiteral("../outside"))||restarted.toggleFavorite(QStringLiteral("../outside")))return 9;
 if(restarted.saveNew(QString(),b))return 10;
 if(!restarted.remove(*copy)||restarted.entries().size()!=1||restarted.load(*copy))return 13;
 QFile broken(QDir(tmp.path()).filePath(QStringLiteral("index.json")));
 if(!broken.open(QIODevice::WriteOnly|QIODevice::Truncate))return 14;
 broken.write("{broken");broken.close();
 if(restarted.saveNew(QStringLiteral("Do not overwrite"),b)||restarted.toggleFavorite(*id))return 15;
 qputenv("OXYGEN_LANGUAGE","ru");if(L("Chat","Чат")!=QString::fromUtf8("Чат"))return 11;
 qputenv("OXYGEN_LANGUAGE","en");if(L("Chat","Чат")!=QStringLiteral("Chat"))return 12;
 return 0;
}
