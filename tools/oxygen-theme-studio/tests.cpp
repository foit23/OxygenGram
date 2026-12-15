#include "../../Telegram/SourceFiles/oxygen/theme/theme_bundle.h"
#include "../../Telegram/SourceFiles/oxygen/theme/avatar_shape.h"
#include "../../Telegram/SourceFiles/oxygen/theme/material_engine.h"
#include <QtWidgets/QApplication>
#include <QtCore/QTemporaryDir>
int main(int argc,char **argv) {
 QApplication app(argc,argv);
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
 // Default must not alter a normal Telegram surface or bubble.
 const auto normal=ThemeConfig();
 const auto base=QColor("#eeeeee"), fg=QColor("#202020");
 if(Material::BubbleColor(normal,base,fg,true,false)!=base)return 12;
 Material::SurfaceCache cache;
 const auto brush=QBrush(base);
 if(cache.brush(normal,1,brush,QImage(),QSize(120,80),1.)!=brush || cache.renders()!=0)return 13;
 const auto glass=ThemeConfig::preset(VisualStyle::LiquidGlass);
 const auto aero=ThemeConfig::preset(VisualStyle::Windows7);
 const auto fluent=ThemeConfig::preset(VisualStyle::Windows10);
 QImage photo(80,80,QImage::Format_RGB32);
 photo.fill(Qt::red);
 { QPainter p(&photo);p.fillRect(QRect(40,0,40,80),Qt::blue); }
 const auto g=Material::RenderSurface(glass,base,photo,QSize(120,80));
 const auto a=Material::RenderSurface(aero,base,photo,QSize(120,80));
 const auto w=Material::RenderSurface(fluent,base,photo,QSize(120,80));
 if(g.isNull() || g==a || a==w || g==w)return 14;
 const auto opaque=Material::RenderSurface(normal,base,QImage(),QSize(12,12));
 if(opaque.pixelColor(5,5)!=base)return 15;
 cache.brush(glass,2,brush,photo,QSize(120,80),2.);
 cache.brush(glass,2,brush,photo,QSize(120,80),2.);
 if(cache.renders()!=1)return 16;
 cache.brush(aero,3,brush,photo,QSize(120,80),2.);
 cache.brush(aero,3,brush,photo,QSize(121,80),2.);
 if(cache.renders()!=3)return 17;
 const auto color=Material::BubbleColor(glass,base,fg,true,false);
 if(Material::Contrast(Material::Over(color,Qt::black),fg)<4.5
  || Material::Contrast(Material::Over(color,Qt::white),fg)<4.5)return 18;
 if(Material::BubbleColor(glass,base,fg,true,true)!=base)return 19;
 auto square=Material::BubblePath(QRectF(0,0,40,20),{0,0,0,0});
 auto rounded=Material::BubblePath(QRectF(0,0,40,20),{32,32,32,32});
 if(!square.contains(QPointF(1,1)) || rounded.contains(QPointF(1,1))
  || !rounded.contains(QPointF(20,10)) || rounded.boundingRect()!=QRectF(0,0,40,20))return 20;
 Material::BubbleGeometryCache geometryCache;
 const auto shape1=geometryCache.get(QSizeF(40,20),{8,8,2,2},1);
 const auto shape2=geometryCache.get(QSizeF(40,20),{8,8,2,2},1);
 if(geometryCache.renders()!=1 || shape1.body!=shape2.body || shape1.shadow.isEmpty())return 21;
 geometryCache.get(QSizeF(42,20),{8,8,2,2},1);
 geometryCache.get(QSizeF(42,20),{0,0,0,0},0);
 if(geometryCache.renders()!=3)return 22;
 auto geometryOnly=normal; geometryOnly.bubbleRadius=4;
 const QColor translucent(255,255,255,230);
 if(Material::BubbleColor(geometryOnly,translucent,fg,false,false)!=translucent)return 23;
 auto noBlur=glass; noBlur.blur=0;
 if(Material::RenderSurface(noBlur,base,photo,QSize(120,80))==g)return 24;
 const auto accent=Material::AccentAgainst(QColor("#0078d7"),Qt::white,Qt::white);
 if(Material::Contrast(accent,Qt::white)<3.)return 25;
 // Clear a cached surface on passthrough, then force a fresh render.
 cache.brush(normal,4,brush,QImage(),QSize(120,80),2.);
 cache.brush(aero,3,brush,photo,QSize(121,80),2.);
 if(cache.renders()!=4)return 26;
 if(ThemeBundle::validSize(QSize(0,1)) || ThemeBundle::validSize(QSize(9000,1))
  || ThemeBundle::validSize(QSize(8192,8192)))return 27;
 if(!ThemeBundle::decode(QByteArray("GIF89a")).isNull())return 28;
 auto badColor=normal.toJson();badColor["accent"]="#805288c1";
 if(ThemeConfig::fromJson(badColor))return 29;
 QImage metadata(12,12,QImage::Format_ARGB32);metadata.fill(Qt::transparent);
 metadata.setPixelColor(5,5,Qt::red);metadata.setText("Comment","private");
 const auto clean=ThemeBundle::decode(ThemeBundle::encodePhoto(metadata));
 if(clean.isNull() || !clean.textKeys().isEmpty() || clean.pixelColor(5,5)!=QColor(Qt::red)
  || clean.pixelColor(0,0).alpha()!=0)return 30;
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
