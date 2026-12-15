#pragma once
#include "theme_bundle.h"
#include "material_engine.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QUuid>
#include <QtCore/QVector>
#include <QtCore/QLockFile>
#include <utility>

namespace Oxygen {
struct LibraryEntry {
 QString id,name;
 bool favorite=false;
};
class ThemeLibrary {
public:
 explicit ThemeLibrary(QString directory):_dir(std::move(directory)) {}
 static constexpr int MaxEntries=64;
 QVector<LibraryEntry> entries() const {
  return readIndex().value_or(QVector<LibraryEntry>());
 }
private:
 std::optional<QVector<LibraryEntry>> readIndex() const {
  QFile f(_dir.filePath(QStringLiteral("index.json")));
  if(!f.exists())return QVector<LibraryEntry>();
  if(!f.open(QIODevice::ReadOnly)||f.size()>65536)return std::nullopt;
  const auto doc=QJsonDocument::fromJson(f.read(65537));
  if(!doc.isArray()||doc.array().size()>MaxEntries)return std::nullopt;
  QVector<LibraryEntry> out;
  for(const auto v:doc.array()) {
   const auto o=v.toObject();
   const auto id=o.value(QStringLiteral("id")).toString();
   const auto name=o.value(QStringLiteral("name")).toString();
   if(!validId(id)||name.isEmpty()||name.size()>80)return std::nullopt;
   if(std::any_of(out.begin(),out.end(),[&](const auto &e){return e.id==id;}))return std::nullopt;
   out.push_back({id,name,o.value(QStringLiteral("favorite")).toBool()});
   if(out.size()>=MaxEntries)break;
  }
  return out;
 }
public:
 std::optional<ThemeBundle> load(const QString &id) const {
  if(!validId(id))return std::nullopt;
  return ThemeBundle::load(bundlePath(id));
 }
 QImage thumbnail(const QString &id) const {
  if(!validId(id))return {};
  QFile file(_dir.filePath(id+QStringLiteral(".png")));
  if(!file.open(QIODevice::ReadOnly)||file.size()>128*1024)return {};
  QImageReader reader(&file,"png");
  reader.setAutoDetectImageFormat(false);
  if(reader.size()!=QSize(160,96))return {};
  return reader.read();
 }
 std::optional<QString> saveNew(QString name,const ThemeBundle &bundle) {
  name=name.trimmed();
  if(name.isEmpty()||name.size()>80||!_dir.mkpath(QStringLiteral(".")))return {};
  QLockFile lock(_dir.filePath(QStringLiteral("index.lock")));
  if(!lock.tryLock(0))return {};
  auto index=readIndex();
  if(!index||index->size()>=MaxEntries)return {};
  auto list=std::move(*index);
  const auto id=QUuid::createUuid().toString(QUuid::WithoutBraces);
  if(!bundle.save(bundlePath(id)))return {};
  const auto thumbPath=_dir.filePath(id+QStringLiteral(".png"));
  const auto preview=Material::RenderSurface(bundle.config,QColor(QStringLiteral("#263449")),
    bundle.chat,QSize(160,96));
  QSaveFile thumb(thumbPath);
  if(thumb.open(QIODevice::WriteOnly)&&preview.save(&thumb,"PNG")) {
   if(!thumb.commit()) QFile::remove(thumbPath);
  }
  list.push_back({id,name,false});
  if(!writeIndex(list)){QFile::remove(bundlePath(id));QFile::remove(thumbPath);return {};}
  return id;
 }
 bool toggleFavorite(const QString &id) {
  if(!validId(id))return false;
  QLockFile lock(_dir.filePath(QStringLiteral("index.lock")));
  if(!lock.tryLock(0))return false;
  auto list=readIndex();
  if(!list)return false;
  for(auto &e:*list)if(e.id==id){e.favorite=!e.favorite;return writeIndex(*list);}
  return false;
 }
 bool remove(const QString &id) {
  if(!validId(id))return false;
  QLockFile lock(_dir.filePath(QStringLiteral("index.lock")));
  if(!lock.tryLock(0))return false;
  auto list=readIndex();
  if(!list)return false;
  const auto it=std::find_if(list->begin(),list->end(),[&](const auto &e){return e.id==id;});
  if(it==list->end())return false;
  list->erase(it);
  if(!writeIndex(*list))return false;
  QFile::remove(bundlePath(id));
  QFile::remove(_dir.filePath(id+QStringLiteral(".png")));
  return true;
 }
private:
 static bool validId(const QString &id) {
  const auto uuid=QUuid::fromString(id);
  return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces)==id;
 }
 QString bundlePath(const QString &id) const {
  return _dir.filePath(id+QStringLiteral(".oxygen-theme"));
 }
 bool writeIndex(const QVector<LibraryEntry> &list) {
  QJsonArray array;
  for(const auto &e:list)array.append(QJsonObject{{QStringLiteral("id"),e.id},
   {QStringLiteral("name"),e.name},{QStringLiteral("favorite"),e.favorite}});
  const auto data=QJsonDocument(array).toJson(QJsonDocument::Compact);
  QSaveFile file(_dir.filePath(QStringLiteral("index.json")));
  return file.open(QIODevice::WriteOnly)&&file.write(data)==data.size()&&file.commit();
 }
 QDir _dir;
};
}
