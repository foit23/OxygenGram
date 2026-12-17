#pragma once
#include "theme_preview.h"
#include "theme_library.h"
#include <QtWidgets/QDialog>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLineEdit>
#include <QtGui/QIcon>
#include <QtCore/QSignalBlocker>
#include <QtCore/QStandardPaths>
#include <QtGui/QPixmap>
#include <functional>
#include <utility>
#include <algorithm>

namespace Oxygen {
class ThemeStudio final : public QDialog {
public:
 using ApplyCallback=std::function<bool(const ThemeBundle &)>;
 explicit ThemeStudio(QWidget *parent=nullptr,ThemeBundle initial={},ApplyCallback apply={},QString libraryPath={},const PreviewPalette &colorsSnapshot={})
 :QDialog(parent),_bundle(std::move(initial)),_apply(std::move(apply)),
 _library(libraryPath.isEmpty()?QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath(QStringLiteral("oxygen-themes")):libraryPath) {
  setWindowTitle(L("Oxygen Theme Studio","Студия тем Oxygen"));
  setWindowIcon(BrandIcon());
  resize(1050,680);
  auto outer=new QVBoxLayout(this);outer->setContentsMargins(22,18,22,18);outer->setSpacing(14);
  auto heading=new QLabel(L("OXYGEN / THEME STUDIO","OXYGEN / СТУДИЯ ТЕМ"),this);
  auto headingFont=heading->font();headingFont.setPointSize(19);headingFont.setBold(true);heading->setFont(headingFont);
  outer->addWidget(heading);
  auto sub=new QLabel(L("Make your messenger yours. Changes stay local.","Сделай мессенджер своим. Изменения хранятся локально."),this);sub->setWordWrap(true);outer->addWidget(sub);
  auto body=new QHBoxLayout;body->setSpacing(18);outer->addLayout(body,1);
  auto tabs=new QTabWidget(this);tabs->setMinimumWidth(340);tabs->setUsesScrollButtons(false);body->addWidget(tabs,0);
  auto page=[&](const QString &title) {
   auto scroll=new QScrollArea(tabs);scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
   auto widget=new QWidget(scroll);auto layout=new QVBoxLayout(widget);layout->setSpacing(9);
   scroll->setWidget(widget);tabs->addTab(scroll,title);return layout;
  };
  auto button=[&](QVBoxLayout *layout,const QString &label,auto fn){
   auto b=new QPushButton(label,this);b->setMinimumHeight(32);layout->addWidget(b);
   connect(b,&QPushButton::clicked,this,fn);return b;
  };
  auto appearance=page(L("Style","Стиль"));auto form=new QFormLayout;appearance->addLayout(form);
  _style=new QComboBox(this);_style->addItems({L("Default","Стандарт"),QStringLiteral("Windows 10"),QStringLiteral("Windows 7"),QStringLiteral("Liquid Glass")});
  form->addRow(L("Preset","Пресет"),_style);
  _radius=slider(form,L("Bubble radius","Скругление"),0,32,&ThemeConfig::bubbleRadius);
  _opacity=slider(form,L("Opacity","Непрозрачность"),15,100,&ThemeConfig::opacity);
  _blur=slider(form,L("Wallpaper blur","Размытие"),0,40,&ThemeConfig::blur);
  _shadow=slider(form,L("Shadow (1 = original)","Тень (1 = исходная)"),0,6,&ThemeConfig::shadow);
  _border=slider(form,L("Border","Обводка"),0,3,&ThemeConfig::border);
  button(appearance,L("Accent color","Акцентный цвет"),[this]{pickColor(_bundle.config.accent);});
  appearance->addStretch();
  auto layoutPage=page(L("Layout","Вёрстка"));auto metrics=new QFormLayout;layoutPage->addLayout(metrics);
  _avatar=new QComboBox(this);_avatar->addItems({L("Circle","Круг"),L("Square","Квадрат"),L("Rounded","Скруглённый"),L("Squircle","Сквиркл"),L("Hexagon","Шестиугольник")});
  metrics->addRow(L("Avatar shape","Форма аватара"),_avatar);
  _family=new QComboBox(this);_family->addItems({L("Sans serif","Без засечек"),L("Serif","С засечками"),L("Monospace","Моноширинный")});
  metrics->addRow(L("Font family","Шрифт"),_family);
  _font=slider(metrics,L("Font size","Размер шрифта"),10,24,&ThemeConfig::fontSize);
  _spacing=slider(metrics,L("Spacing","Отступы"),4,24,&ThemeConfig::spacing);
  _avatarSize=slider(metrics,L("Avatar size","Размер аватара"),24,64,&ThemeConfig::avatarSize);
  auto note=new QLabel(L("Font, spacing and avatar size are preview-only until native layout integration is verified.","Шрифты, отступы и размер аватаров пока работают только в предпросмотре."),this);
  note->setWordWrap(true);layoutPage->addWidget(note);layoutPage->addStretch();
  auto colors=page(L("Colors","Цвета"));
  colorRow(colors,L("Incoming bubble","Входящие"),&ThemeConfig::incoming);
  colorRow(colors,L("Outgoing bubble","Исходящие"),&ThemeConfig::outgoing);
  colorRow(colors,L("Sidebar color","Цвет списка"),&ThemeConfig::sidebarColor);
  colorRow(colors,L("Panel color","Цвет панелей"),&ThemeConfig::headerColor);
  colors->addStretch();
  auto photos=page(L("Photos","Фото"));
  button(photos,L("Choose chat photo","Фото чата"),[this]{choosePhoto(_bundle.chat);});
  button(photos,L("Choose sidebar photo","Фото списка"),[this]{choosePhoto(_bundle.sidebar);});
  button(photos,L("Clear chat photo","Убрать фото чата"),[this]{_bundle.chat={};refresh();});
  button(photos,L("Clear sidebar photo","Убрать фото списка"),[this]{_bundle.sidebar={};refresh();});photos->addStretch();
  auto library=page(L("Library","Библиотека"));
  _list=new QListWidget(this);_list->setIconSize(QSize(96,58));_list->setMinimumHeight(220);library->addWidget(_list,1);
  button(library,L("Save current theme","Сохранить текущую тему"),[this]{saveTheme(_bundle);});
  button(library,L("Load selected","Загрузить выбранную"),[this]{loadSelected();});
  button(library,L("Duplicate selected","Дублировать выбранную"),[this]{
   const auto b=_library.load(selectedId());if(!b){error();return;}saveTheme(*b);
  });
  button(library,L("Toggle favorite","Избранное / убрать"),[this]{
   const auto id=selectedId();if(!_library.toggleFavorite(id)){error();return;}reloadLibrary(id);
  });
  button(library,L("Delete selected","Удалить выбранную"),[this]{
   const auto id=selectedId();
   if(id.isEmpty())return;
   if(QMessageBox::question(this,L("Delete theme","Удалить тему"),L("Remove the saved copy? The active theme is not changed.","Удалить сохранённую копию? Активная тема не изменится."))!=QMessageBox::Yes)return;
   if(!_library.remove(id)){error();return;}reloadLibrary();
  });
  button(library,L("Import .oxygen-theme","Импорт .oxygen-theme"),[this]{importTheme();});
  button(library,L("Export .oxygen-theme","Экспорт .oxygen-theme"),[this]{exportTheme();});
  connect(_list,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem*){loadSelected();});
  auto right=new QVBoxLayout;body->addLayout(right,1);
  auto label=new QLabel(L("LIVE PREVIEW  •  sample chat","ПРЕДПРОСМОТР  •  пример чата"),this);right->addWidget(label);
  _preview=new ThemePreview(this,colorsSnapshot);right->addWidget(_preview,1);
  auto disclaimer=new QLabel(L("Native chat materials and colors may be adjusted for contrast. Preview is illustrative.","Материалы и цвета реального чата могут корректироваться для контрастности. Предпросмотр демонстрационный."),this);
  disclaimer->setWordWrap(true);right->addWidget(disclaimer);
  auto footer=new QHBoxLayout;outer->addLayout(footer);
  auto reset=new QPushButton(L("Reset","Сброс"),this);footer->addWidget(reset);
  connect(reset,&QPushButton::clicked,this,[this]{_bundle=ThemeBundle();refresh();});
  footer->addStretch();
  auto cancel=new QPushButton(_apply?L("Cancel","Отмена"):L("Close","Закрыть"),this);footer->addWidget(cancel);
  connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
  if(_apply){
   auto applyButton=new QPushButton(L("Apply theme","Применить тему"),this);applyButton->setDefault(true);footer->addWidget(applyButton);
   connect(applyButton,&QPushButton::clicked,this,[this]{if(!_apply(_bundle)){error();return;}accept();});
  }
  connect(_style,&QComboBox::currentIndexChanged,this,[this](int i){
   if(i<0)return;
   auto &c=_bundle.config;
   const auto old=ThemeConfig::preset(c.style);
   const auto next=ThemeConfig::preset(VisualStyle(i));
   if(c.accent==old.accent)c.accent=next.accent;
   if(c.bubbleRadius==old.bubbleRadius)c.bubbleRadius=next.bubbleRadius;
   if(c.opacity==old.opacity)c.opacity=next.opacity;
   if(c.blur==old.blur)c.blur=next.blur;
   c.style=next.style;
   refresh();
  });
  connect(_avatar,&QComboBox::currentIndexChanged,this,[this](int i){if(i>=0){_bundle.config.avatar=AvatarShape(i);refresh();}});
  connect(_family,&QComboBox::currentIndexChanged,this,[this](int i){if(i>=0){_bundle.config.fontFamily=i;refresh();}});
  reloadLibrary();refresh();
 }
private:
 using IntField=int ThemeConfig::*;
 using ColorField=QColor ThemeConfig::*;
 QSlider *slider(QFormLayout *form,const QString &label,int min,int max,IntField field){
  auto s=new QSlider(Qt::Horizontal,this);s->setRange(min,max);
  auto row=new QWidget(this);auto layout=new QHBoxLayout(row);layout->setContentsMargins(0,0,0,0);
  auto value=new QLabel(QString::number(_bundle.config.*field),row);value->setMinimumWidth(28);
  layout->addWidget(s,1);layout->addWidget(value);form->addRow(label,row);
  _sliders.push_back({s,value,field});
  connect(s,&QSlider::valueChanged,this,[this,field](int v){_bundle.config.*field=v;refresh();});
  return s;
 }
 void colorRow(QVBoxLayout *layout,const QString &label,ColorField field){
  auto row=new QHBoxLayout;layout->addLayout(row);
  auto pick=new QPushButton(label,this);auto clear=new QPushButton(L("Auto","Авто"),this);
  _colorButtons.push_back({pick,field});
  row->addWidget(pick,1);row->addWidget(clear);
  connect(pick,&QPushButton::clicked,this,[this,field]{pickColor(_bundle.config.*field);});
  connect(clear,&QPushButton::clicked,this,[this,field]{_bundle.config.*field=QColor();refresh();});
 }
 void pickColor(QColor &target){
  const auto color=QColorDialog::getColor(target.isValid()?target:_bundle.config.accent,this);
  if(color.isValid()){target=color;refresh();}
 }
 void error(){QMessageBox::warning(this,QStringLiteral("OxygenGram"),L("Could not load or save the item. Check file, library limit and permissions.","Не удалось загрузить или сохранить. Проверь файл, лимит библиотеки и права доступа."));}
 void choosePhoto(QImage &target){
  const auto path=QFileDialog::getOpenFileName(this,L("Choose photo","Выбрать фото"),{},L("Photos (*.png *.jpg *.jpeg)","Фото (*.png *.jpg *.jpeg)"));
  if(path.isEmpty())return;auto image=ThemeBundle::loadPhoto(path);if(image.isNull()){error();return;}
  target=image;refresh();
 }
 void importTheme(){
  const auto path=QFileDialog::getOpenFileName(this,L("Import theme","Импорт темы"),{},QStringLiteral("Oxygen (*.oxygen-theme)"));
  if(path.isEmpty())return;const auto b=ThemeBundle::load(path);if(!b){error();return;}_bundle=*b;refresh();
 }
 void exportTheme(){
  auto path=QFileDialog::getSaveFileName(this,L("Export theme","Экспорт темы"),{},QStringLiteral("Oxygen (*.oxygen-theme)"));
  if(path.isEmpty())return;if(!path.endsWith(QStringLiteral(".oxygen-theme"),Qt::CaseInsensitive))path+=QStringLiteral(".oxygen-theme");
  if(!_bundle.save(path))error();
 }
 QString selectedId()const{return _list->currentItem()?_list->currentItem()->data(Qt::UserRole).toString():QString();}
 void reloadLibrary(const QString &select={}){
  auto entries=_library.entries();
  std::stable_sort(entries.begin(),entries.end(),[](const auto &a,const auto &b){return a.favorite&&!b.favorite;});
  _list->clear();
  for(const auto &e:entries){
   auto item=new QListWidgetItem((e.favorite?QStringLiteral("★  "):QString())+e.name,_list);
   item->setData(Qt::UserRole,e.id);
   const auto image=_library.thumbnail(e.id);
   if(!image.isNull())item->setIcon(QIcon(QPixmap::fromImage(image)));
   if(e.id==select)_list->setCurrentItem(item);
  }
 }
 void saveTheme(const ThemeBundle &bundle){
  bool ok=false;const auto name=QInputDialog::getText(this,L("Save theme","Сохранить тему"),L("Name","Название"),QLineEdit::Normal,{},&ok);
  if(!ok)return;const auto id=_library.saveNew(name,bundle);if(!id){error();return;}reloadLibrary(*id);
 }
 void loadSelected(){const auto b=_library.load(selectedId());if(!b){error();return;}_bundle=*b;refresh();}
 void refresh(){
  const QSignalBlocker style(_style),avatar(_avatar),family(_family);
  _style->setCurrentIndex(int(_bundle.config.style));_avatar->setCurrentIndex(int(_bundle.config.avatar));_family->setCurrentIndex(_bundle.config.fontFamily);
  for(const auto &entry:_sliders){const QSignalBlocker block(entry.slider);const auto value=_bundle.config.*entry.field;entry.slider->setValue(value);entry.value->setText(QString::number(value));}
  for(const auto &[button,field]:_colorButtons){
   const auto color=_bundle.config.*field;
   QPixmap swatch(18,18);swatch.fill(color.isValid()?color:Qt::transparent);
   button->setIcon(QIcon(swatch));
   button->setToolTip(color.isValid()?color.name():L("Auto","Авто"));
  }
  _preview->setBundle(_bundle);
 }
 struct SliderEntry{QSlider *slider;QLabel *value;IntField field;};
 ThemeBundle _bundle;ApplyCallback _apply;ThemeLibrary _library;
 ThemePreview *_preview=nullptr;QListWidget *_list=nullptr;
 QComboBox *_style=nullptr,*_avatar=nullptr,*_family=nullptr;
 QSlider *_radius=nullptr,*_opacity=nullptr,*_blur=nullptr,*_shadow=nullptr,*_border=nullptr,*_font=nullptr,*_spacing=nullptr,*_avatarSize=nullptr;
 QVector<SliderEntry> _sliders;
 QVector<std::pair<QPushButton*,ColorField>> _colorButtons;
};
}
