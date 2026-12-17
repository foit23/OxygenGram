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
// Read-only client colours and wallpaper, never part of a saved theme.
struct PreviewPalette {
 QColor background = QColor(24,35,54);
 QColor sidebar = QColor(38,52,73), header = sidebar, composer = sidebar;
 QColor text = Qt::white, name = text, activeName = text;
 QColor active = QColor(55,93,136);
 QColor incoming = sidebar, outgoing = QColor(52,72,97);
 QColor incomingText = text, outgoingText = text;
 QColor incomingShadow = QColor(0,0,0,35), outgoingShadow = incomingShadow;
 QImage wallpaper;
};

class ThemePreview final : public QWidget {
public:
 explicit ThemePreview(QWidget *parent=nullptr, const PreviewPalette &colors={}):QWidget(parent),_colors(colors) {setMinimumSize(360,300);}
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
  const auto &v=_colors;
  p.fillRect(rect(),v.background);
  p.save();p.setClipRect(chat);
  Material::DrawCover(p,QRectF(chat),_bundle.chat.isNull()?v.wallpaper:_bundle.chat);
  p.restore();
  const auto panelPhoto=Material::HasStyle(c)&&!c.headerColor.isValid()?_bundle.chat:QImage();
  const auto panel=[&](Material::SurfaceCache &cache,QRect area,QColor base,QColor color,const QImage &photo) {
   p.save();
   p.setBrushOrigin(area.topLeft());
   p.fillRect(area,Material::PanelBrush(cache,c,_revision,QBrush(base),v.text,color,photo,area.size(),devicePixelRatioF()));
   p.restore();
  };
  panel(_sidebarCache,sidebar,v.sidebar,c.sidebarColor,_bundle.sidebar);
  panel(_headerCache,header,v.header,c.headerColor,panelPhoto);
  auto font=c.fontFamily==2?QFontDatabase::systemFont(QFontDatabase::FixedFont):p.font();
  if(c.fontFamily==1){font.setFamily(QStringLiteral("serif"));font.setStyleHint(QFont::Serif);}
  font.setPixelSize(c.fontSize);
  p.setFont(font);p.setPen(v.name);
  PaintMark(p,QRectF(12,12,30,30));
  p.drawText(QRect(48,0,side-52,56),Qt::AlignVCenter,L("Chats","Чаты"));
  p.drawText(header.adjusted(16,0,-12,0),Qt::AlignVCenter,L("Design team","Команда дизайна"));
  const auto avatar=qMin(c.avatarSize,qMax(24,side/3));
  const auto rowH=qMax(avatar+2*pad,52);
  for(int i=0;i<4;++i){
   const auto y=64+i*rowH;
   if(y+rowH>height())break;
   if(i==0){
    p.fillRect(QRect(0,y,side,rowH),Material::RowColor(v.active,v.activeName,c.sidebarColor,true));
    if(Material::HasAccent(c))p.fillRect(QRect(0,y,3,rowH),c.accent);
   }
   p.fillPath(AvatarPath(QRectF(pad,y+(rowH-avatar)/2.,avatar,avatar),c.avatar),c.accent);
   p.setPen(i==0?v.activeName:v.name);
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
   const auto fg=i==1?v.outgoingText:v.incomingText;
   const auto color=Material::BubbleColor(c,i==1?v.outgoing:v.incoming,fg,i==1,false);
   if(c.shadow>0){
    auto shadow=i==1?v.outgoingShadow:v.incomingShadow;
    shadow.setAlpha(qMin(255,shadow.alpha()*c.shadow));
    p.fillPath(shape.translated(0,2).subtracted(shape),shadow);
   }
   p.fillPath(shape,color);
   if(c.border>0){
    auto edge=c.accent;edge.setAlpha(100);
    p.save();p.setClipPath(shape);p.strokePath(shape,QPen(edge,c.border*2));p.restore();
   }
   p.setPen(fg);p.drawText(r.adjusted(pad,0,-pad,0),Qt::AlignVCenter|Qt::TextWordWrap,texts[i]);
  }
  const auto composer=QRectF(side+pad,height()-48,chat.width()-2*pad,36);
  panel(_composerCache,QRect(side,height()-58,chat.width(),58),v.composer,c.headerColor,panelPhoto);
  p.setPen(v.text);p.drawText(composer.adjusted(12,0,-40,0),Qt::AlignVCenter,L("Write a message…","Написать сообщение…"));
  p.setBrush(c.accent);p.setPen(Qt::NoPen);p.drawEllipse(QRectF(composer.right()-30,composer.y()+6,24,24));
 }
private:
 PreviewPalette _colors;
 ThemeBundle _bundle;
 quint64 _revision=0;
 Material::SurfaceCache _sidebarCache,_headerCache,_composerCache;
};
}
