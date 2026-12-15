#pragma once
#include "theme_bundle.h"
#include "avatar_shape.h"
#include "material_engine.h"
#include "studio_locale.h"
#include "brand/oxygen_mark.h"
#include <QtGui/QPainter>
#include <QtGui/QFontDatabase>
#include <QtCore/QStringList>
#include <QtWidgets/QWidget>

namespace Oxygen {
class ThemePreview final : public QWidget {
public:
 explicit ThemePreview(QWidget *parent=nullptr):QWidget(parent) {setMinimumSize(440,340);}
 void setBundle(const ThemeBundle &bundle) {_bundle=bundle;++_revision;update();}
protected:
 void paintEvent(QPaintEvent *) override {
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
  const auto &c=_bundle.config;
  const auto side=width()/3;
  const auto pad=c.spacing;
  const auto chat=QRect(side,0,width()-side,height());
  const auto sidebar=QRect(0,0,side,height());
  const auto header=QRect(side,0,width()-side,56);
  p.fillRect(rect(),QColor(QStringLiteral("#182336")));
  p.save();p.setClipRect(chat);Material::DrawCover(p,QRectF(chat),_bundle.chat);p.restore();
  const auto panelColor=QColor(QStringLiteral("#263449"));
  const auto sideBase=QBrush(c.sidebarColor.isValid()?Material::Mix(panelColor,c.sidebarColor,.25):panelColor);
  const auto headerBase=QBrush(c.headerColor.isValid()?Material::Mix(panelColor,c.headerColor,.25):panelColor);
  p.fillRect(sidebar,_sidebarCache.brush(c,_revision,sideBase,_bundle.sidebar,sidebar.size(),devicePixelRatioF()));
  p.save();p.setBrushOrigin(header.topLeft());
  p.fillRect(header,_headerCache.brush(c,_revision,headerBase,
   Material::HasStyle(c)?_bundle.chat:QImage(),header.size(),devicePixelRatioF()));p.restore();
  auto font=c.fontFamily==2?QFontDatabase::systemFont(QFontDatabase::FixedFont):p.font();
  if(c.fontFamily==1){font.setFamily(QStringLiteral("serif"));font.setStyleHint(QFont::Serif);}
  font.setPixelSize(c.fontSize);
  p.setFont(font);p.setPen(Qt::white);
  PaintMark(p,QRectF(12,12,30,30));
  p.drawText(QRect(48,0,side-52,56),Qt::AlignVCenter,L("Chats","Чаты"));
  p.drawText(header.adjusted(16,0,-12,0),Qt::AlignVCenter,L("Design team","Команда дизайна"));
  const auto avatar=qMin(c.avatarSize,qMax(24,side/3));
  const auto rowH=qMax(avatar+2*pad,52);
  for(int i=0;i<4;++i){
   const auto y=64+i*rowH;
   if(y+rowH>height())break;
   if(i==0){auto selected=c.accent;selected.setAlpha(70);p.fillRect(QRect(0,y,side,rowH),selected);}
   p.fillPath(AvatarPath(QRectF(pad,y+(rowH-avatar)/2.,avatar,avatar),c.avatar),c.accent);
   p.setPen(Qt::white);
   p.drawText(QRect(avatar+pad+6,y,qMax(0,side-avatar-pad-8),rowH),Qt::AlignVCenter,
    i==0?L("Design","Дизайн"):i==1?L("Friends","Друзья"):i==2?L("Notes","Заметки"):L("Work","Работа"));
  }
  const auto msgW=qMax(60,int(chat.width()*.76)-pad);
  const auto msgH=qMax(42,c.fontSize*2+pad);
  const auto texts=QStringList{L("How does it look?","Как выглядит?"),
   L("Love the new theme!","Новая тема супер!"),L("Let's make it ours.","Сделаем по-своему.")};
  for(int i=0;i<3;++i){
   const auto r=QRectF(i==1?width()-msgW-pad:side+pad,70+i*(msgH+pad),msgW,msgH);
   if(r.bottom()>height()-60)break;
   const auto radius=qreal(c.bubbleRadius);
   const auto shape=Material::BubblePath(r,{radius,radius,radius,radius});
   const auto color=Material::BubbleColor(c,QColor(i==1?QStringLiteral("#344861"):QStringLiteral("#263449")),Qt::white,i==1,false);
   if(c.shadow>0)p.fillPath(shape.translated(0,c.shadow).subtracted(shape),QColor(0,0,0,90));
   p.fillPath(shape,color);
   if(c.border>0){p.save();p.setClipPath(shape);p.strokePath(shape,QPen(c.accent,c.border*2));p.restore();}
   p.setPen(Qt::white);p.drawText(r.adjusted(pad,0,-pad,0),Qt::AlignVCenter|Qt::TextWordWrap,texts[i]);
  }
  const auto composer=QRectF(side+pad,height()-48,chat.width()-2*pad,36);
  p.setPen(Qt::NoPen);p.setBrush(headerBase);p.drawRoundedRect(composer,12,12);
  p.setPen(QColor(QStringLiteral("#d1dce9")));p.drawText(composer.adjusted(12,0,-40,0),Qt::AlignVCenter,L("Write a message…","Написать сообщение…"));
  p.setBrush(c.accent);p.setPen(Qt::NoPen);p.drawEllipse(QRectF(composer.right()-30,composer.y()+6,24,24));
 }
private:
 ThemeBundle _bundle;
 quint64 _revision=0;
 Material::SurfaceCache _sidebarCache,_headerCache;
};
}
