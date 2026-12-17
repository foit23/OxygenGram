#include "../../Telegram/SourceFiles/oxygen/theme/theme_studio.h"
#include <QtCore/QTemporaryDir>
#include <QtWidgets/QApplication>

int main(int argc, char **argv) {
	QApplication app(argc, argv);
	using namespace Oxygen;
	QTemporaryDir directory;
	if (!directory.isValid()) return 1;
	qputenv("OXYGEN_LANGUAGE", "en");
	for (const auto dark : { false, true }) {
		auto v = PreviewPalette();
		v.text = dark ? Qt::white : Qt::black;
		v.name = v.incomingText = v.outgoingText = v.text;
		v.sidebar = v.header = v.composer = dark ? Qt::black : Qt::white;
		v.incoming = v.outgoing = v.sidebar;
		v.wallpaper = QImage(10, 10, QImage::Format_RGB32);
		v.wallpaper.fill(Qt::green);
		auto bundle = ThemeBundle();
		auto &c = bundle.config;
		c.sidebarColor = dark ? QColor(20, 33, 56) : QColor(196, 226, 251);
		c.headerColor = dark ? QColor(44, 32, 63) : QColor(248, 215, 187);
		c.incoming = dark ? QColor(22, 56, 32) : QColor(200, 245, 220);
		c.outgoing = dark ? QColor(74, 34, 20) : QColor(250, 220, 198);
		if (!Material::OverridePattern(c, false) || Material::OverridePattern(c, true)) return 2;
		if (Material::Contrast(Material::PanelColor(v.sidebar, v.text, v.text), v.text) < 4.5) return 3;
		auto preview = ThemePreview(nullptr, v);
		preview.resize(720, 440);
		preview.setBundle(bundle);
		auto image = QImage(preview.size(), QImage::Format_RGB32);
		preview.render(&image);
		if (image.pixelColor(4, 420) != c.sidebarColor
			|| image.pixelColor(710, 5) != c.headerColor
			|| image.pixelColor(710, 430) != c.headerColor) return 4;
		if (image.pixelColor(320, 76) != c.incoming
			|| image.pixelColor(500, 130) != c.outgoing
			|| image.pixelColor(700, 300) != QColor(Qt::green)) return 5;
		if (Material::BubbleColor(c, v.outgoing, v.text, true, true) != v.outgoing) return 6;
		c.style = VisualStyle::Windows7;
		preview.setBundle(bundle);
		preview.render(&image);
		if (image.pixelColor(710, 5) != c.headerColor
			|| image.pixelColor(710, 50) != c.headerColor) return 7;
		preview.setBundle({});
		preview.render(&image);
		if (image.pixelColor(710, 5) != v.header || image.pixelColor(4, 420) != v.sidebar) return 8;
		ThemeBundle applied;
		auto studio = ThemeStudio(nullptr, bundle, [&](const ThemeBundle &value) {
			applied = value;
			return true;
		}, directory.path(), v);
		for (auto combo : studio.findChildren<QComboBox*>()) {
			const auto glass = combo->findText(QStringLiteral("Liquid Glass"));
			if (glass >= 0) combo->setCurrentIndex(glass);
		}
		for (auto button : studio.findChildren<QPushButton*>()) {
			if (button->text() == QStringLiteral("Apply theme")) button->click();
		}
		if (applied.config.style != VisualStyle::LiquidGlass
			|| applied.config.headerColor != c.headerColor
			|| applied.config.sidebarColor != c.sidebarColor
			|| applied.config.outgoing != c.outgoing
			|| applied.config.incoming != c.incoming
			|| !applied.chat.isNull()) return 9;
	}
	return 0;
}
