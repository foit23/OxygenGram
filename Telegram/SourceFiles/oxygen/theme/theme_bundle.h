// OxygenGram local-only theme bundle. No executable content or remote assets.
#pragma once
#include "theme_config.h"
#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QBuffer>
#include <QtGui/QImageReader>
#include <QtGui/QImage>
#include <optional>

namespace Oxygen {
struct ThemeBundle {
 ThemeConfig config;
 QImage chat;
 QImage sidebar;
 static constexpr qint64 MaxFile = 24 * 1024 * 1024;
 static constexpr int MaxPixels = 16 * 1024 * 1024;
 static QImage decode(const QByteArray &bytes) {
  if (bytes.size()>8*1024*1024) return {};
  QBuffer buffer;
  buffer.setData(bytes);
  if (!buffer.open(QIODevice::ReadOnly)) return {};
  QImageReader reader(&buffer);
  reader.setDecideFormatFromContent(true);
  const auto size=reader.size();
  if (!size.isValid() || qint64(size.width())*size.height()>MaxPixels) return {};
  if (reader.format()!="png" && reader.format()!="jpeg" && reader.format()!="jpg") return {};
  reader.setAutoTransform(true);
  return reader.read();
 }
 static QImage loadPhoto(const QString &path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly) || f.size()>8*1024*1024) return {};
  return decode(f.read(8*1024*1024+1));
 }
 bool save(const QString &path) const {
  auto o=config.toJson();
  const auto encode=[&](const char *name,const QImage &image) {
   if (image.isNull()) return true;
   if(qint64(image.width())*image.height()>MaxPixels) return false;
   QByteArray bytes; QBuffer buffer(&bytes);
   if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer,"PNG") || bytes.size()>8*1024*1024) return false;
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
   const auto raw=QByteArray::fromBase64Encoding(v.toString().toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
   if(!raw) return false;
   image=decode(raw.decoded); return !image.isNull();
  };
  if(!read("chat",result.chat)||!read("sidebar",result.sidebar)) return std::nullopt;
  return result;
 }
};
}
