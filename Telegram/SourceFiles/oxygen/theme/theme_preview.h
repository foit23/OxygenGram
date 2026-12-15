#pragma once
#include "theme_bundle.h"
#include "avatar_shape.h"
#include "material_engine.h"
#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtWidgets/QWidget>

namespace Oxygen {
class ThemePreview final : public QWidget {
public:
 explicit ThemePreview(QWidget *parent=nullptr):QWidget(parent) { setMinimumSize(360,220); }
 void setBundle(const ThemeBundle &bundle) { _bundle=bundle; ++_revision; update(); }
protected:
 void paintEvent(QPaintEvent *) override {
  QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
  const auto &c=_bundle.config;
  const auto glass=c.style==VisualStyle::LiquidGlass;
  const auto aero=c.style==VisualStyle::Windows7;
  const auto side=width()/3;
  const auto panel=QColor(30,40,55,c.opacity*255/100);
  p.fillRect(rect(),QColor("#344866"));
  const auto photo=[&](const QRect &r,const QImage &im) {
   if(im.isNull()) return;
   const auto scaled=im.size().scaled(r.size(),Qt::KeepAspectRatioByExpanding);
   const QRect target(r.center()-QPoint(scaled.width()/2,scaled.height()/2),scaled);
   p.save(); p.setClipRect(r); p.drawImage(target,im); p.restore();
  };
  photo(QRect(side,0,width()-side,height()),_bundle.chat);
  photo(QRect(0,0,side,height()),_bundle.sidebar);
  const auto base=QBrush(QColor("#263449"));
  const auto sidebar=QRect(0,0,side,height());
  const auto header=QRect(side,0,width()-side,44);
  p.fillRect(sidebar,_sidebarCache.brush(c,_revision,base,_bundle.sidebar,sidebar.size(),devicePixelRatioF()));
  p.save(); p.setBrushOrigin(header.topLeft());
  p.fillRect(header,_headerCache.brush(c,_revision,base,
   Material::HasStyle(c)?_bundle.chat:QImage(),header.size(),devicePixelRatioF()));
  p.restore();
  p.setPen(Qt::white); p.drawText(QRect(10,0,side-10,44),Qt::AlignVCenter,QStringLiteral("Chats"));
  p.drawText(QRect(side+12,0,width()-side-12,44),Qt::AlignVCenter,QStringLiteral("OxygenGram"));
  for(int i=0;i<3;++i) {
   const QRectF av(10,54+i*46,30,30);
   p.fillPath(AvatarPath(av,c.avatar),c.accent);
   p.setPen(Qt::white); p.drawText(QRect(47,54+i*46,side-47,30),Qt::AlignVCenter,QStringLiteral("Chat %1").arg(i+1));
  }
  for(int i=0;i<3;++i) {
   const auto w=(width()-side)*0.72;
   const QRectF r(i==1?width()-w-12:side+12,58+i*42,w,34);
   const auto bubble=Material::BubbleColor(c,QColor(i==1?"#344861":"#263449"),Qt::white,i==1,false);
   p.setBrush(bubble);
   p.setPen(glass||aero?QPen(QColor(255,255,255,100)):QPen(Qt::NoPen));
   p.drawPath(Material::BubblePath(r,{qreal(c.bubbleRadius),qreal(c.bubbleRadius),qreal(c.bubbleRadius),qreal(c.bubbleRadius)}));
   p.setPen(Qt::white); p.drawText(r.adjusted(8,0,-8,0),Qt::AlignVCenter,QStringLiteral("Preview message"));
  }
 }
private:
 ThemeBundle _bundle;
 quint64 _revision=0;
 Material::SurfaceCache _sidebarCache,_headerCache;
};
}
