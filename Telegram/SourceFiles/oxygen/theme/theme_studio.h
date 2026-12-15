#pragma once
#include "theme_preview.h"
#include <QtWidgets/QDialog>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QLabel>
#include <QtCore/QSignalBlocker>
#include <functional>
#include <utility>

namespace Oxygen {
class ThemeStudio final : public QDialog {
public:
 using ApplyCallback = std::function<bool(const ThemeBundle &)>;
 explicit ThemeStudio(QWidget *parent=nullptr, ThemeBundle initial={}, ApplyCallback apply={})
 : QDialog(parent), _bundle(std::move(initial)), _apply(std::move(apply)) {
  setWindowTitle(QStringLiteral("Oxygen Theme Studio"));
  auto layout=new QVBoxLayout(this);
  _preview=new ThemePreview(this); layout->addWidget(_preview);
  auto form=new QFormLayout; layout->addLayout(form);
  _style=new QComboBox(this);
  _style->addItems({"Default","Windows 10","Windows 7","Liquid Glass"});
  form->addRow("Style",_style);
  _avatar=new QComboBox(this);
  _avatar->addItems({"Circle","Square","Rounded","Squircle","Hexagon"});
  form->addRow("Avatar",_avatar);
  _radius=slider(form,"Bubble radius",0,32);
  _opacity=slider(form,"Opacity",15,100);
  _blur=slider(form,"Wallpaper blur",0,40);
  connect(_style,&QComboBox::currentIndexChanged,this,[this](int i){
   const auto shape=_bundle.config.avatar;
   _bundle.config=ThemeConfig::preset(VisualStyle(i));
   _bundle.config.avatar=shape; refresh();
  });
  connect(_avatar,&QComboBox::currentIndexChanged,this,[this](int i){_bundle.config.avatar=AvatarShape(i);refresh();});
  connect(_radius,&QSlider::valueChanged,this,[this](int v){_bundle.config.bubbleRadius=v;refresh();});
  connect(_opacity,&QSlider::valueChanged,this,[this](int v){_bundle.config.opacity=v;refresh();});
  connect(_blur,&QSlider::valueChanged,this,[this](int v){_bundle.config.blur=v;refresh();});
  const auto button=[&](const QString &label,auto fn){
   auto b=new QPushButton(label,this);layout->addWidget(b);
   connect(b,&QPushButton::clicked,this,fn);
  };
  button("Accent color",[this]{const auto c=QColorDialog::getColor(_bundle.config.accent,this);if(c.isValid()){_bundle.config.accent=c;refresh();}});
  button("Chat photo",[this]{choosePhoto(_bundle.chat);});
  button("Sidebar photo",[this]{choosePhoto(_bundle.sidebar);});
  button("Clear photos",[this]{_bundle.chat={};_bundle.sidebar={};refresh();});
  button("Import theme",[this]{
   const auto p=QFileDialog::getOpenFileName(this,"Import theme",{},"Oxygen themes (*.oxygen-theme)");
   if(p.isEmpty())return;
   const auto b=ThemeBundle::load(p);
   if(!b){error();return;} _bundle=*b;refresh();
  });
  button("Export theme",[this]{
   auto p=QFileDialog::getSaveFileName(this,"Export theme",{},"Oxygen themes (*.oxygen-theme)");
   if(p.isEmpty())return;
   if(!p.endsWith(".oxygen-theme",Qt::CaseInsensitive))p+=".oxygen-theme";
   if(!_bundle.save(p))error();
  });
  if (_apply) {
   auto note = new QLabel(QStringLiteral("Materials apply to chat panels, normal dialog rows and solid message bubbles. Patterned/torn bubbles and other controls retain Telegram styling. Opacity is limited for readability; blur uses local photos, not the desktop."), this);
   note->setWordWrap(true);
   layout->addWidget(note);
   button("Apply theme",[this]{if(!_apply(_bundle)){error();return;} accept();});
   button("Cancel",[this]{reject();});
  }
  button("Reset to defaults",[this]{_bundle=ThemeBundle();refresh();});
  refresh();
 }
private:
 QSlider *slider(QFormLayout *form,const QString &label,int min,int max) {
  auto s=new QSlider(Qt::Horizontal,this);s->setRange(min,max);form->addRow(label,s);return s;
 }
 void error(){QMessageBox::warning(this,"OxygenGram","Invalid theme or image, or file could not be saved.");}
 void choosePhoto(QImage &target){
  const auto p=QFileDialog::getOpenFileName(this,"Choose photo",{},"Photos (*.png *.jpg *.jpeg)");
  if(p.isEmpty())return;
  auto im=ThemeBundle::loadPhoto(p);if(im.isNull()){error();return;}
  target=im;refresh();
 }
 void refresh(){
  const QSignalBlocker s(_style),a(_avatar),r(_radius),o(_opacity),b(_blur);
  _style->setCurrentIndex(int(_bundle.config.style));_avatar->setCurrentIndex(int(_bundle.config.avatar));
  _radius->setValue(_bundle.config.bubbleRadius);_opacity->setValue(_bundle.config.opacity);_blur->setValue(_bundle.config.blur);
  _preview->setBundle(_bundle);
 }
 ThemeBundle _bundle;
 ApplyCallback _apply;
 ThemePreview *_preview=nullptr;
 QComboBox *_style=nullptr,*_avatar=nullptr;
 QSlider *_radius=nullptr,*_opacity=nullptr,*_blur=nullptr;
};
}
