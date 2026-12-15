// OxygenGram local-only theme bundle. No executable content or remote assets.
#pragma once
#include "theme_config.h"
#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QBuffer>
#include <QtGui/QImageReader>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <optional>

namespace Oxygen {
struct ThemeBundle {
 ThemeConfig config;
 QImage chat;
 QImage sidebar;
 static constexpr qint64 MaxAsset = 8 * 1024 * 1024;
 static constexpr qint64 MaxFile = 24 * 1024 * 1024;
 static constexpr qint64 MaxPixels = 16 * 1024 * 1024;
 static constexpr int MaxDimension = 8192;
 static bool validSize(QSize size) {
  return size.width()>0 && size.height()>0
   && size.width()<=MaxDimension && size.height()<=MaxDimension
   && qint64(size.width())*size.height()<=MaxPixels;
 }
 // Only select the PNG or JPEG decoder after checking the actual magic bytes.
 static QImage decode(const QByteArray &bytes) {
  if (bytes.isEmpty() || bytes.size()>MaxAsset) return {};
  const auto png = bytes.startsWith(QByteArray::fromHex("89504e470d0a1a0a"));
  const auto jpeg = bytes.startsWith(QByteArray::fromHex("ffd8ff"));
  if (!png && !jpeg) return {};
  QBuffer buffer;
  buffer.setData(bytes);
  if (!buffer.open(QIODevice::ReadOnly)) return {};
  QImageReader reader(&buffer,png?QByteArray("png"):QByteArray("jpeg"));
  reader.setAutoDetectImageFormat(false);
  reader.setAutoTransform(true);
  if (!validSize(reader.size())) return {};
  const auto decoded=reader.read();
  if (decoded.isNull() || !validSize(decoded.size())) return {};
  // Keep pixels only: don't export embedded EXIF/text metadata or a source path.
  QImage clean(decoded.size(),QImage::Format_ARGB32_Premultiplied);
  if (clean.isNull()) return {};
  clean.fill(Qt::transparent);
  {
   QPainter p(&clean);
   p.setCompositionMode(QPainter::CompositionMode_Source);
   p.drawImage(QRect(QPoint(),clean.size()),decoded);
  }
  return clean;
 }
 static QImage loadPhoto(const QString &path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly) || f.size()>MaxAsset) return {};
  return decode(f.read(MaxAsset+1));
 }
 // Try lossless PNG first; large camera images can exceed 8 MiB as PNG
 // even when the input JPEG was small. For opaque images fall back to JPEG;
 // for alpha images reduce dimensions rather than losing transparency.
 static QByteArray encodePhoto(QImage image) {
  if (image.isNull() || !validSize(image.size())) return {};
  for (int attempt=0;attempt<5;++attempt) {
   QByteArray bytes;
   {
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer,"PNG")) return {};
   }
   if (bytes.size()<=MaxAsset) return bytes;
   if (!image.hasAlphaChannel() || image.pixelColor(0,0).alpha()==255) {
    // All imported images are ARGB; never drop genuine transparency.
    bool opaque=true;
    const auto argb=image.convertToFormat(QImage::Format_ARGB32);
    for(int y=0;y<argb.height() && opaque;++y) {
     const auto row=reinterpret_cast<const QRgb*>(argb.constScanLine(y));
     for(int x=0;x<argb.width();++x) if(qAlpha(row[x])!=255){opaque=false;break;}
    }
    if(opaque) {
     bytes.clear();
     QBuffer buffer(&bytes);
     if(buffer.open(QIODevice::WriteOnly) && image.save(&buffer,"JPEG",90)
        && bytes.size()<=MaxAsset) return bytes;
    }
   }
   image=image.scaled(qMax(1,image.width()*3/4),qMax(1,image.height()*3/4),
    Qt::KeepAspectRatio,Qt::SmoothTransformation);
   if(image.isNull()) return {};
  }
  return {};
 }
 bool save(const QString &path) const {
  auto o=config.toJson();
  if (!ThemeConfig::fromJson(o)) return false;
  const auto encode=[&](const char *name,const QImage &image) {
   if (image.isNull()) return true;
   const auto bytes=encodePhoto(image);
   if(bytes.isEmpty()) return false;
   o.insert(QLatin1String(name),QString::fromLatin1(bytes.toBase64()));
   return true;
  };
  if(!encode("chat",chat)||!encode("sidebar",sidebar)) return false;
  const auto bytes=QJsonDocument(o).toJson(QJsonDocument::Compact);
  if(bytes.size()>MaxFile) return false;
  QSaveFile f(path);
  return f.open(QIODevice::WriteOnly) && f.write(bytes)==bytes.size() && f.commit();
 }
 static std::optional<ThemeBundle> load(const QString &path) {
  QFile f(path);
  if(!f.open(QIODevice::ReadOnly)||f.size()>MaxFile) return std::nullopt;
  const auto bytes=f.read(MaxFile+1);
  if(bytes.size()>MaxFile) return std::nullopt;
  QJsonParseError error;
  const auto doc=QJsonDocument::fromJson(bytes,&error);
  if(error.error!=QJsonParseError::NoError || !doc.isObject()) return std::nullopt;
  const auto o=doc.object();
  const auto cfg=ThemeConfig::fromJson(o);
  if(!cfg) return std::nullopt;
  ThemeBundle result; result.config=*cfg;
  const auto read=[&](const char *key,QImage &image) {
   const auto v=o.value(QLatin1String(key));
   if(v.isUndefined()) return true;
   if(!v.isString()) return false;
   const auto encoded=v.toString();
   if(encoded.size()>((MaxAsset+2)/3)*4) return false;
   const auto raw=QByteArray::fromBase64Encoding(encoded.toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
   if(!raw) return false;
   image=decode(raw.decoded); return !image.isNull();
  };
  if(!read("chat",result.chat)||!read("sidebar",result.sidebar)) return std::nullopt;
  return result;
 }
};
}
