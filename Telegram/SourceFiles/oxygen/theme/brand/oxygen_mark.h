#pragma once
#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainterPath>
#include <QtGui/QIcon>
#include <QtGui/QPixmap>
namespace Oxygen {
inline void PaintMark(QPainter &p,const QRectF &rect) {
 p.save();
 p.setRenderHint(QPainter::Antialiasing);
 p.translate(rect.topLeft());p.scale(rect.width()/128.,rect.height()/128.);
 QLinearGradient bg(0,0,128,128);
 bg.setColorAt(0,QColor(QStringLiteral("#183650")));
 bg.setColorAt(1,QColor(QStringLiteral("#10182f")));
 p.setPen(Qt::NoPen);p.setBrush(bg);p.drawRoundedRect(QRectF(0,0,128,128),30,30);
 QLinearGradient ring(22,16,106,108);
 ring.setColorAt(0,QColor(QStringLiteral("#70f4e3")));
 ring.setColorAt(1,QColor(QStringLiteral("#579bff")));
 p.setBrush(Qt::NoBrush);p.setPen(QPen(QBrush(ring),11,Qt::SolidLine,Qt::RoundCap));
 p.drawArc(QRectF(29,29,70,70),38*16,300*16);
 p.setPen(Qt::NoPen);p.setBrush(QColor(QStringLiteral("#efffff")));
 p.drawEllipse(QRectF(94,24,12,12));
 p.restore();
}
inline QIcon BrandIcon() {
 QIcon icon;
 for(const auto size:{16,24,32,48,64,128,256}) {
  QPixmap pixmap(size,size);pixmap.fill(Qt::transparent);
  {QPainter p(&pixmap);PaintMark(p,QRectF(0,0,size,size));}
  icon.addPixmap(pixmap);
 }
 return icon;
}
}
