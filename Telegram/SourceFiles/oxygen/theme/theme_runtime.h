// UI-thread-only integration with the Telegram profile. No server API calls.
#pragma once

#include "oxygen/theme/theme_bundle.h"
#include "settings.h"

#include <QtCore/QDir>
#include <QtCore/QThread>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <algorithm>

namespace Oxygen {
namespace Runtime {

struct State {
	ThemeBundle bundle;
	QString path;
	quint64 revision = 0;
};

inline State &ActiveState() {
	static State state;
	return state;
}

inline bool OnGuiThread() {
	return qApp && QThread::currentThread() == qApp->thread();
}

inline QString ActivePath() {
	const auto dir = cWorkingDir();
	return dir.isEmpty()
		? QString()
		: QDir(dir).filePath(QStringLiteral("tdata/oxygen-active.oxygen-theme"));
}

inline const ThemeBundle &Active() {
	static const ThemeBundle defaults;
	if (!OnGuiThread()) {
		return defaults;
	}
	auto &state = ActiveState();
	const auto path = ActivePath();
	if (path.isEmpty()) {
		return defaults;
	}
	if (state.path != path) {
		state.path = path;
		state.bundle = ThemeBundle::load(path).value_or(ThemeBundle());
		++state.revision;
	}
	return state.bundle;
}

inline quint64 Revision() {
	if (!OnGuiThread()) {
		return 0;
	}
	(void)Active();
	return ActiveState().revision;
}

inline bool Apply(const ThemeBundle &bundle) {
	if (!OnGuiThread()) {
		return false;
	}
	const auto path = ActivePath();
	if (path.isEmpty() || !bundle.save(path)) {
		return false;
	}
	auto &state = ActiveState();
	state.path = path;
	state.bundle = bundle;
	++state.revision;
	for (const auto widget : QApplication::allWidgets()) {
		widget->update();
	}
	return true;
}

// Cover crop without creating an intermediate full-sized image each paint.
inline void DrawCover(QPainter &p, const QRectF &target, const QImage &image) {
	if (image.isNull() || target.isEmpty()) {
		return;
	}
	const auto scale = std::max(
		target.width() / image.width(),
		target.height() / image.height());
	const auto w = target.width() / scale;
	const auto h = target.height() / scale;
	const auto source = QRectF(
		(image.width() - w) / 2,
		(image.height() - h) / 2,
		w,
		h);
	p.save();
	p.setRenderHint(QPainter::SmoothPixmapTransform);
	p.drawImage(target, image, source);
	p.restore();
}

// Tint with the existing palette so normal and dark Telegram text remain
// readable. The tile is bounded and cached, not resized for each row.
inline QBrush SidebarBrush(const QBrush &base, int width, qreal dpr) {
	const auto &bundle = Active();
	if (bundle.sidebar.isNull() || width <= 0 || !OnGuiThread()) {
		return base;
	}
	struct Cache {
		quint64 revision = 0;
		QSize size;
		QColor tint;
		QBrush brush;
	};
	static Cache cache;
	const auto pixelWidth = qBound(1, qRound(width * dpr), 2048);
	const auto size = QSize(pixelWidth, qBound(1, qRound(640 * dpr), 2048));
	const auto tint = base.color();
	const auto revision = Revision();
	if (cache.revision != revision || cache.size != size || cache.tint != tint) {
		auto image = QImage(size, QImage::Format_ARGB32_Premultiplied);
		image.fill(tint);
		{
			auto painter = QPainter(&image);
			DrawCover(painter, QRectF(QPointF(), QSizeF(size)), bundle.sidebar);
			auto overlay = tint;
			overlay.setAlpha(180);
			painter.fillRect(image.rect(), overlay);
		}
		// Match logical width even when the texture size was capped.
		auto brush = QBrush(image);
		brush.setColor(tint);
		brush.setTransform(QTransform::fromScale(
			qreal(width) / size.width(), 640. / size.height()));
		cache = { revision, size, tint, brush };
	}
	return cache.brush;
}

} // namespace Runtime
} // namespace Oxygen
