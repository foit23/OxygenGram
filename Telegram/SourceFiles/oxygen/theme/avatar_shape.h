#pragma once
#include "theme_config.h"
#include <QtGui/QPainterPath>
#include <QtGui/QPainter>
#include <QtGui/QImage>
#include <cmath>

namespace Oxygen {
inline QPainterPath AvatarPath(const QRectF &rect, AvatarShape shape) {
 QPainterPath p;
 switch(shape) {
 case AvatarShape::Circle: p.addEllipse(rect); break;
 case AvatarShape::Square: p.addRect(rect); break;
 case AvatarShape::Rounded: p.addRoundedRect(rect,rect.width()*0.22,rect.height()*0.22); break;
 case AvatarShape::Squircle: {
  constexpr double pi=3.14159265358979323846;
  for(int i=0;i<128;++i) {
   const auto t=2*pi*i/128;
   const auto x=std::cos(t), y=std::sin(t);
   const QPointF point(rect.center().x()+rect.width()/2*std::copysign(std::sqrt(std::abs(x)),x),
    rect.center().y()+rect.height()/2*std::copysign(std::sqrt(std::abs(y)),y));
   if(i==0) p.moveTo(point); else p.lineTo(point);
  }
  p.closeSubpath(); break;
 }
 case AvatarShape::Hexagon:
  p.moveTo(rect.left()+rect.width()*0.25,rect.top());
  p.lineTo(rect.left()+rect.width()*0.75,rect.top());
  p.lineTo(rect.right(),rect.center().y());
  p.lineTo(rect.left()+rect.width()*0.75,rect.bottom());
  p.lineTo(rect.left()+rect.width()*0.25,rect.bottom());
  p.lineTo(rect.left(),rect.center().y());
  p.closeSubpath(); break;
 }
 return p;
}
inline QImage ApplyAvatarShape(QImage image, AvatarShape shape) {
 if (image.isNull() || shape == AvatarShape::Square) return image;
 const auto size = image.size();
 auto mask = QImage(size, QImage::Format_ARGB32_Premultiplied);
 mask.fill(Qt::transparent);
 {
  QPainter p(&mask);
  p.setRenderHint(QPainter::Antialiasing);
  p.fillPath(AvatarPath(QRectF(QPointF(), QSizeF(size)), shape), Qt::white);
 }
 auto result = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
 mask.setDevicePixelRatio(result.devicePixelRatio());
 {
  QPainter p(&result);
  p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
  p.drawImage(0, 0, mask);
 }
 return result;
}
}
