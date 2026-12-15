// UI-thread-only integration with the Telegram profile. No server API calls.
#pragma once

#include "oxygen/theme/theme_bundle.h"
#include "oxygen/theme/material_engine.h"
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
	QString workingDir;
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
	const auto dir = cWorkingDir();
	if (dir.isEmpty()) {
		return defaults;
	}
	if (state.workingDir != dir) {
		state.workingDir = dir;
		state.path = QDir(dir).filePath(QStringLiteral("tdata/oxygen-active.oxygen-theme"));
		state.bundle = ThemeBundle::load(state.path).value_or(ThemeBundle());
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

inline void ClearSurfaceCaches();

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
	state.workingDir = cWorkingDir();
	// Re-read the canonical stored images so Apply and restart show the same result.
	state.bundle = ThemeBundle::load(path).value_or(bundle);
	++state.revision;
	ClearSurfaceCaches();
	for (const auto widget : QApplication::allWidgets()) {
		widget->update();
	}
	return true;
}

// Preserve the existing shared chat background call site.
inline void DrawCover(QPainter &p, const QRectF &target, const QImage &image) {
	Material::DrawCover(p, target, image);
}

enum class SurfaceRole { Sidebar, SidebarChrome, ChatHeader, Composer, ReplyPanel, MainMenu };
inline auto &SurfaceCaches() {
	static std::array<Material::SurfaceCache, 6> caches;
	return caches;
}

inline void ClearSurfaceCaches() {
	for (auto &cache : SurfaceCaches()) cache.clear();
}

inline bool SidebarUsesTexture() {
	const auto &bundle = Active();
	return Material::HasStyle(bundle.config) || !bundle.sidebar.isNull() || bundle.config.sidebarColor.isValid();
}

inline QBrush SurfaceBrush(const QBrush &base, QSize logical, qreal dpr,
		SurfaceRole role) {
	if (!OnGuiThread()) return base;
	const auto &bundle = Active();
	const auto sidebar = role == SurfaceRole::Sidebar
		|| role == SurfaceRole::SidebarChrome;
	static const QImage noPhoto;
	const auto &photo = sidebar ? bundle.sidebar
		: role == SurfaceRole::MainMenu ? noPhoto : bundle.chat;
	// Default chrome must keep the original Telegram palette; only the
	// independently configured sidebar wallpaper overrides it.
	const auto custom = sidebar ? bundle.config.sidebarColor : bundle.config.headerColor;
	auto safeBase = base;
	if (custom.isValid() && base.style() == Qt::SolidPattern) {
		for (const auto amount : { .25, .15, .05 }) {
			const auto candidate = Material::Mix(base.color(), custom, amount);
			if (std::abs(Material::Luminance(candidate) - Material::Luminance(base.color())) <= .07) {
				safeBase = QBrush(candidate);
				break;
			}
		}
	}
	if (!Material::HasStyle(bundle.config) && role != SurfaceRole::Sidebar) {
		SurfaceCaches()[static_cast<int>(role)].clear();
		return safeBase;
	}
	return SurfaceCaches()[static_cast<int>(role)].brush(
		bundle.config, Revision(), safeBase, photo, logical, dpr);
}

inline QBrush SidebarBrush(const QBrush &base, int width, qreal dpr) {
	return SurfaceBrush(base, QSize(width, 640), dpr, SurfaceRole::Sidebar);
}

inline Material::BubbleGeometry BubbleGeometry(QSizeF size,
		std::array<qreal, 4> radii, qreal shadow) {
	if (!OnGuiThread()) {
		return { Material::BubblePath(QRectF(QPointF(), size), radii), {} };
	}
	static Material::BubbleGeometryCache cache;
	return cache.get(size, radii, shadow);
}

// Bubble colors may run thousands of times while scrolling. Cache a small
// set of results by revision and the actual upstream palette colors.
inline QColor BubbleColor(QColor base, QColor fg, bool outgoing, bool selected) {
	const auto &config = Active().config;
	if (!Material::HasBubbleOverride(config) || !OnGuiThread()) return base;
	struct Entry {
		quint64 revision = 0;
		QColor base, fg, result;
		bool outgoing = false, selected = false, valid = false;
	};
	static std::array<Entry, 12> entries;
	static size_t next = 0;
	const auto revision = Revision();
	for (const auto &entry : entries) {
		if (entry.valid && entry.revision == revision && entry.base == base
			&& entry.fg == fg && entry.outgoing == outgoing
			&& entry.selected == selected) return entry.result;
	}
	const auto color = Material::BubbleColor(config, base, fg, outgoing, selected);
	entries[next++ % entries.size()] = { revision, base, fg, color,
		outgoing, selected, true };
	return color;
}

} // namespace Runtime
} // namespace Oxygen
