#include "../../Telegram/SourceFiles/oxygen/theme/theme_bundle.h"
#include "../../Telegram/SourceFiles/oxygen/theme/avatar_shape.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QTemporaryDir>
int main(int argc,char **argv) {
 QCoreApplication app(argc,argv);
 using namespace Oxygen;
 for(int i=0;i<4;++i){
  auto c=ThemeConfig::preset(VisualStyle(i));
  auto r=ThemeConfig::fromJson(c.toJson());
  if(!r || r->style!=c.style || r->bubbleRadius!=c.bubbleRadius)return 1;
 }
 for(int i=0;i<5;++i){
  const auto shape=AvatarShape(i);
  if(AvatarPath(QRectF(0,0,40,40),shape).isEmpty())return 2;
  QImage source(64,64,QImage::Format_ARGB32_Premultiplied);
  source.fill(Qt::red);
  const auto result=ApplyAvatarShape(source,shape);
  if(result.size()!=source.size() || result.pixelColor(32,32)!=QColor(Qt::red))return 9;
  if((result.pixelColor(0,0).alpha()==255)!=(shape==AvatarShape::Square))return 10;
 }
 QImage retina(64,64,QImage::Format_ARGB32_Premultiplied);
 retina.fill(Qt::red);retina.setDevicePixelRatio(2.);
 const auto retinaMask=ApplyAvatarShape(retina,AvatarShape::Hexagon);
 if(retinaMask.devicePixelRatio()!=2. || retinaMask.pixelColor(32,32)!=QColor(Qt::red) || retinaMask.pixelColor(0,0).alpha()!=0)return 11;
 auto invalid=ThemeConfig().toJson();invalid["opacity"]=101;
 if(ThemeConfig::fromJson(invalid))return 3;
 QTemporaryDir dir;if(!dir.isValid())return 4;
 ThemeBundle b;b.chat=QImage(32,32,QImage::Format_RGB32);b.chat.fill(Qt::red);
 b.sidebar=QImage(16,16,QImage::Format_RGB32);b.sidebar.fill(Qt::blue);
 const auto path=dir.filePath("test.oxygen-theme");
 if(!b.save(path))return 5;
 const auto r=ThemeBundle::load(path);
 if(!r || r->chat.pixelColor(0,0)!=QColor(Qt::red) || r->sidebar.pixelColor(0,0)!=QColor(Qt::blue))return 6;
 QFile f(path);if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate))return 7;
 f.write("{bad");f.close();if(ThemeBundle::load(path))return 8;
 return 0;
}
