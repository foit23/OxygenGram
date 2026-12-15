// Separate process persistence test: no Telegram account or profile needed.
#include "../../Telegram/SourceFiles/oxygen/theme/theme_bundle.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtCore/QFileInfo>

int main(int argc, char **argv) {
 QCoreApplication app(argc, argv);
 const auto args=app.arguments();
 using namespace Oxygen;
 if(args.size()==3) {
  const auto path=args[2];
  if(args[1]==QStringLiteral("write")) {
   ThemeBundle b;
   b.config=ThemeConfig::preset(VisualStyle::LiquidGlass);
   b.config.avatar=AvatarShape::Hexagon;
   b.config.accent=QColor(QStringLiteral("#123abc"));
   b.chat=QImage(32,32,QImage::Format_ARGB32_Premultiplied);
   b.chat.fill(Qt::red);
   b.sidebar=QImage(16,16,QImage::Format_ARGB32_Premultiplied);
   b.sidebar.fill(Qt::blue);
   return b.save(path)?0:1;
  }
  if(args[1]==QStringLiteral("read")) {
   const auto b=ThemeBundle::load(path);
   return b && b->config.style==VisualStyle::LiquidGlass
    && b->config.avatar==AvatarShape::Hexagon
    && b->config.accent==QColor(QStringLiteral("#123abc"))
    && b->config.blur==24 && b->config.opacity==65
    && b->chat.size()==QSize(32,32) && b->chat.pixelColor(0,0)==QColor(Qt::red)
    && b->sidebar.size()==QSize(16,16) && b->sidebar.pixelColor(0,0)==QColor(Qt::blue)?0:2;
  }
  if(args[1]==QStringLiteral("reset")) return ThemeBundle().save(path)?0:3;
  if(args[1]==QStringLiteral("default")) {
   const auto b=ThemeBundle::load(path);
   return b && b->config.style==VisualStyle::Default
    && b->config.avatar==AvatarShape::Circle && b->chat.isNull() && b->sidebar.isNull()?0:4;
  }
  return 5;
 }
 QTemporaryDir dir;
 if(!dir.isValid())return 6;
 const auto file=dir.filePath(QStringLiteral("oxygen-active.oxygen-theme"));
 for(const auto mode:{ "write","read","reset","default" }) {
  QProcess child;
  child.setProcessChannelMode(QProcess::ForwardedChannels);
  child.start(QCoreApplication::applicationFilePath(),{QString::fromLatin1(mode),file});
  if(!child.waitForStarted(5000) || !child.waitForFinished(30000)
   || child.exitStatus()!=QProcess::NormalExit || child.exitCode()!=0) {
   child.kill();child.waitForFinished();return 7;
  }
 }
 return 0;
}
