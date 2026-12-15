// OxygenGram theme configuration, independent of Telegram networking.
#pragma once
#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <QtGui/QColor>
#include <optional>
#include <cmath>

namespace Oxygen {
enum class VisualStyle { Default, Windows10, Windows7, LiquidGlass };
enum class AvatarShape { Circle, Square, Rounded, Squircle, Hexagon };
struct ThemeConfig {
 VisualStyle style = VisualStyle::Default;
 AvatarShape avatar = AvatarShape::Circle;
 QColor accent = QColor(QStringLiteral("#5288c1"));
 int bubbleRadius = 12;
 int opacity = 100;
 int blur = 0;
 int fontSize = 14;
 int spacing = 12;
 int avatarSize = 40;
 int shadow = 1;
 int border = 0;
 int fontFamily = 0;
 QColor incoming, outgoing, sidebarColor, headerColor;
 static ThemeConfig preset(VisualStyle style) {
  ThemeConfig c; c.style = style;
  switch (style) {
   case VisualStyle::Default: break;
   case VisualStyle::Windows10: c.bubbleRadius=0; c.accent=QColor(QStringLiteral("#0078d7")); c.opacity=90; c.blur=12; break;
   case VisualStyle::Windows7: c.bubbleRadius=5; c.accent=QColor(QStringLiteral("#3988cb")); c.opacity=85; c.blur=12; break;
   case VisualStyle::LiquidGlass: c.bubbleRadius=20; c.accent=QColor(QStringLiteral("#8fa4ff")); c.opacity=65; c.blur=24; break;
  }
  return c;
 }
 QJsonObject toJson() const {
  return {{QStringLiteral("version"),2},{QStringLiteral("style"),int(style)},{QStringLiteral("avatar"),int(avatar)},
   {QStringLiteral("accent"),accent.name()},{QStringLiteral("bubbleRadius"),bubbleRadius},{QStringLiteral("opacity"),opacity},{QStringLiteral("blur"),blur},
   {QStringLiteral("fontSize"),fontSize},{QStringLiteral("spacing"),spacing},
   {QStringLiteral("avatarSize"),avatarSize},{QStringLiteral("shadow"),shadow},
   {QStringLiteral("border"),border},{QStringLiteral("fontFamily"),fontFamily},
   {QStringLiteral("incoming"),incoming.isValid()?incoming.name():QString()},
   {QStringLiteral("outgoing"),outgoing.isValid()?outgoing.name():QString()},
   {QStringLiteral("sidebarColor"),sidebarColor.isValid()?sidebarColor.name():QString()},
   {QStringLiteral("headerColor"),headerColor.isValid()?headerColor.name():QString()}};
 }
 static std::optional<ThemeConfig> fromJson(const QJsonObject &o) {
  const auto version=o.value(QStringLiteral("version")).toDouble(-1);
  if (version!=1 && version!=2) return std::nullopt;
  const auto bounded = [&](const char *key,int max)->int {
   const auto v=o.value(QLatin1String(key));
   if (!v.isDouble()) return -1;
   const auto d=v.toDouble();
   if (!std::isfinite(d) || d<0 || d>max || d!=int(d)) return -1;
   return int(d);
  };
  const auto s=bounded("style",3), a=bounded("avatar",4),
   r=bounded("bubbleRadius",32), p=bounded("opacity",100), b=bounded("blur",40);
  const auto accentText = o.value(QStringLiteral("accent")).toString();
  const QColor color(accentText);
  if(s<0 || a<0 || r<0 || p<15 || b<0 || !color.isValid() || accentText.size()!=7 || !accentText.startsWith(QLatin1Char('#')) || color.alpha()!=255) return std::nullopt;
  ThemeConfig c; c.style=VisualStyle(s); c.avatar=AvatarShape(a);
  c.accent=color; c.bubbleRadius=r; c.opacity=p; c.blur=b;
  if(version==2) {
   c.fontSize=bounded("fontSize",24);c.spacing=bounded("spacing",24);
   c.avatarSize=bounded("avatarSize",64);c.shadow=bounded("shadow",6);
   c.border=bounded("border",3);c.fontFamily=bounded("fontFamily",2);
   if(c.fontSize<10 || c.spacing<4 || c.avatarSize<24 || c.shadow<0 || c.border<0 || c.fontFamily<0) return std::nullopt;
   const auto readColor=[&](const char *key,QColor &out) {
    const auto v=o.value(QLatin1String(key));
    if(!v.isString()) return false;
    const auto t=v.toString();
    if(t.isEmpty()) {out=QColor();return true;}
    const QColor col(t);
    if(t.size()!=7 || !t.startsWith(QLatin1Char('#')) || !col.isValid() || col.alpha()!=255) return false;
    out=col;return true;
   };
   if(!readColor("incoming",c.incoming)||!readColor("outgoing",c.outgoing)
    ||!readColor("sidebarColor",c.sidebarColor)||!readColor("headerColor",c.headerColor)) return std::nullopt;
  }
  return c;
 }
};
}
