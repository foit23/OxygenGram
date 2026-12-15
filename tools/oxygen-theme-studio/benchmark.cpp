// Synthetic CPU rendering benchmark, not full Telegram process performance.
#include "../../Telegram/SourceFiles/oxygen/theme/material_engine.h"
#include <QtWidgets/QApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QTextStream>
#include <ctime>
#ifdef Q_OS_LINUX
#include <sys/resource.h>
#endif

int main(int argc,char **argv) {
 QApplication app(argc,argv);
 using namespace Oxygen;
 QTextStream out(stdout);
 out << "style,iterations,wall_ms,cpu_ms,surface_renders,geometry_renders,peak_process_rss_kib\n";
 QImage photo(1280,720,QImage::Format_RGB32);
 {QPainter p(&photo);QLinearGradient g(0,0,1280,720);
  g.setColorAt(0,Qt::red);g.setColorAt(1,Qt::blue);p.fillRect(photo.rect(),g);}
 for(int i=0;i<4;++i){
  auto c=ThemeConfig::preset(VisualStyle(i));
  Material::SurfaceCache surfaces;
  Material::BubbleGeometryCache shapes;
  QImage canvas(800,600,QImage::Format_ARGB32_Premultiplied);
  const auto base=QBrush(QColor(QStringLiteral("#263449")));
  constexpr int iterations=300;
  QElapsedTimer timer;timer.start();
  const auto start=std::clock();
  for(int n=0;n<iterations;++n){
   const auto brush=surfaces.brush(c,1,base,photo,QSize(240,600),1.);
   auto geometry=shapes.get(QSizeF(240,36+n%8),{qreal(c.bubbleRadius),qreal(c.bubbleRadius),3.,3.},1.);
   QPainter p(&canvas);p.fillRect(canvas.rect(),Qt::black);
   p.fillRect(QRect(0,0,240,600),brush);
   p.translate(260,30+n%10);
   p.fillPath(geometry.body,Material::BubbleColor(c,base.color(),Qt::white,true,false));
  }
  const auto cpu=1000.*(std::clock()-start)/CLOCKS_PER_SEC;
  long peak=-1;
#ifdef Q_OS_LINUX
  struct rusage usage{};
  if(getrusage(RUSAGE_SELF,&usage)==0)peak=usage.ru_maxrss;
#endif
  out << i << ',' << iterations << ',' << timer.elapsed() << ',' << cpu << ','
   << surfaces.renders() << ',' << shapes.renders() << ',' << peak << '\n';
  if(surfaces.renders()!=1 || shapes.renders()!=8)return 1;
 }
 return 0;
}
