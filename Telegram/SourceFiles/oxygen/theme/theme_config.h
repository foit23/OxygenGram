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
  return {{QStringLiteral("version"),1},{QStringLiteral("style"),int(style)},{QStringLiteral("avatar"),int(avatar)},
   {QStringLiteral("accent"),accent.name()},{QStringLiteral("bubbleRadius"),bubbleRadius},{QStringLiteral("opacity"),opacity},{QStringLiteral("blur"),blur}};
 }
 static std::optional<ThemeConfig> fromJson(const QJsonObject &o) {
  if (o.value(QStringLiteral("version")).toDouble(-1)!=1) return std::nullopt;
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
  c.accent=color; c.bubbleRadius=r; c.opacity=p; c.blur=b; return c;
 }
};
}
