#pragma once
#include "theme_bundle.h"
#include "avatar_shape.h"
#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtWidgets/QWidget>

namespace Oxygen {
class ThemePreview final : public QWidget {
public:
 explicit ThemePreview(QWidget *parent=nullptr):QWidget(parent) { setMinimumSize(360,220); }
 void setBundle(const ThemeBundle &bundle) { _bundle=bundle; update(); }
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
  QLinearGradient gradient(0,0,0,height());
  auto top=aero?QColor("#bde4ff"):panel;
  auto bottom=aero?QColor("#3878ad"):panel;
  if (!_bundle.sidebar.isNull()) {
   top.setAlpha(180); bottom.setAlpha(180);
  }
  gradient.setColorAt(0,top);
  gradient.setColorAt(1,bottom);
  p.fillRect(QRect(0,0,side,height()),gradient);
  p.fillRect(QRect(side,0,width()-side,44),panel);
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
   p.setBrush(i==1?c.accent:panel);
   p.setPen(glass||aero?QPen(QColor(255,255,255,100)):QPen(Qt::NoPen));
   p.drawRoundedRect(r,c.bubbleRadius,c.bubbleRadius);
   p.setPen(Qt::white); p.drawText(r.adjusted(8,0,-8,0),Qt::AlignVCenter,QStringLiteral("Preview message"));
  }
 }
private:
 ThemeBundle _bundle;
};
}
