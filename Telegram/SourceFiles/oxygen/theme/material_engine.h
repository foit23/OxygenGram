// OxygenGram CPU material renderer. All surfaces are painted in Qt logical
// coordinates; no desktop capture, platform compositor or GPU is required.
#pragma once

#include "theme_config.h"
#include <QtCore/QSize>
#include <QtGui/QBrush>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QLinearGradient>
#include <QtGui/QTransform>
#include <algorithm>
#include <array>
#include <cmath>

namespace Oxygen::Material {

inline bool HasStyle(const ThemeConfig &c) {
	return c.style != VisualStyle::Default;
}
inline bool HasAccent(const ThemeConfig &c) {
	return HasStyle(c) || c.accent != ThemeConfig().accent;
}
inline bool HasBubbleOverride(const ThemeConfig &c) {
	return HasAccent(c) || c.bubbleRadius != ThemeConfig().bubbleRadius
		|| c.opacity != ThemeConfig().opacity || c.shadow != 1 || c.border != 0
		|| c.incoming.isValid() || c.outgoing.isValid();
}
inline QColor Mix(QColor a, QColor b, qreal weight) {
	weight = std::clamp(weight, 0., 1.);
	const auto channel = [&](int x, int y) {
		return qRound(x + (y - x) * weight);
	};
	return QColor(channel(a.red(), b.red()), channel(a.green(), b.green()),
		channel(a.blue(), b.blue()), channel(a.alpha(), b.alpha()));
}
inline QColor Over(QColor front, QColor back) {
	const auto alpha = front.alphaF();
	front.setAlpha(255);
	back.setAlpha(255);
	return Mix(back, front, alpha);
}
inline qreal Luminance(QColor c) {
	const auto channel = [](qreal s) {
		return s <= .04045 ? s / 12.92 : std::pow((s + .055) / 1.055, 2.4);
	};
	return .2126 * channel(c.redF()) + .7152 * channel(c.greenF())
		+ .0722 * channel(c.blueF());
}
inline qreal Contrast(QColor a, QColor b) {
	const auto x = Luminance(a), y = Luminance(b);
	return (std::max(x, y) + .05) / (std::min(x, y) + .05);
}

// A manual panel colour has priority over the preset gradient. Keep the
// native text legible, using the smallest necessary blend towards the base.
inline QColor PanelColor(QColor base, QColor requested, QColor foreground) {
	if (!requested.isValid()) return base;
	if (Contrast(requested, foreground) >= 4.5) return requested;
	if (Contrast(base, foreground) < 4.5) return base;
	auto low = 0., high = 1.;
	for (auto i = 0; i != 8; ++i) {
		const auto amount = (low + high) / 2.;
		if (Contrast(Mix(base, requested, amount), foreground) >= 4.5) {
			low = amount;
		} else {
			high = amount;
		}
	}
	return Mix(base, requested, low);
}

inline QColor RowColor(QColor native, QColor foreground, QColor requested, bool active) {
	if (!requested.isValid()) return native;
	// Keep the active and hover states distinct from the ordinary row.
	return PanelColor(native, Mix(native, requested, active ? .55 : .85), foreground);
}

inline bool OverridePattern(const ThemeConfig &c, bool selected) {
	return !selected && c.outgoing.isValid();
}

// Accent a control only when its existing foreground/background pair remains
// distinguishable. This deliberately does not replace Telegram's palette.
inline QColor AccentAgainst(QColor original, QColor accent, QColor adjacent) {
	if (Contrast(original, adjacent) < 3.) return original;
	accent.setAlpha(255);
	for (int step = 4; step >= 0; --step) {
		const auto candidate = Mix(original, accent, step / 4.);
		if (Contrast(candidate, adjacent) >= 3.) return candidate;
	}
	return original;
}

// Keep Telegram's text colors. Reduce tint or raise opacity if a requested
// color would make ordinary message text hard to read over light/dark photos.
// If the upstream palette is already low contrast, retain it rather than
// silently changing its foreground or pretending that it has been repaired.
inline QColor BubbleColor(const ThemeConfig &c, QColor base, QColor fg,
		bool outgoing, bool selected) {
	if (selected || !HasBubbleOverride(c)) return base;
	const auto custom = outgoing ? c.outgoing : c.incoming;
	if (!HasAccent(c) && c.opacity == 100 && !custom.isValid()) return base;
	if (custom.isValid() && c.opacity == 100) return PanelColor(base, custom, fg);
	if (Contrast(base, fg) < 4.5 && !custom.isValid()) return base;
	const auto tint = custom.isValid() ? 1. : HasAccent(c) ? (outgoing ? .32 : (HasStyle(c) ? .06 : 0.)) : 0.;
	const auto requested = (c.opacity != 100 || HasStyle(c))
		? std::max(70, c.opacity) : 100;
	for (int step = 0; step != 5; ++step) {
		auto color = Mix(base, custom.isValid() ? custom : c.accent, tint * (4 - step) / 4.);
		for (int opacity = requested; ; opacity = std::min(100, opacity + 5)) {
			color.setAlpha(qRound(opacity * 2.55));
			if (Contrast(Over(color, Qt::black), fg) >= 4.5
				&& Contrast(Over(color, Qt::white), fg) >= 4.5) return color;
			if (opacity == 100) break;
		}
	}
	return base;
}

// Corner order is top-left, top-right, bottom-left, bottom-right. Clamp to
// each piece's actual dimensions, including selected subranges of a message.
inline QPainterPath BubblePath(QRectF rect, std::array<qreal, 4> r) {
	QPainterPath path;
	if (rect.isEmpty()) return path;
	const auto limit = std::min(rect.width(), rect.height()) / 2.;
	for (auto &v : r) v = std::clamp(v, 0., limit);
	const auto x = rect.x(), y = rect.y();
	const auto right = x + rect.width(), bottom = y + rect.height();
	path.moveTo(x + r[0], y);
	path.lineTo(right - r[1], y);
	path.quadTo(right, y, right, y + r[1]);
	path.lineTo(right, bottom - r[3]);
	path.quadTo(right, bottom, right - r[3], bottom);
	path.lineTo(x + r[2], bottom);
	path.quadTo(x, bottom, x, bottom - r[2]);
	path.lineTo(x, y + r[0]);
	path.quadTo(x, y, x + r[0], y);
	path.closeSubpath();
	return path;
}

struct BubbleGeometry {
	QPainterPath body;
	QPainterPath shadow;
};

// Geometry is local to the bubble, so scrolling never invalidates it.
// Keep a small fixed-size cache, including selection fragments.
class BubbleGeometryCache {
public:
	BubbleGeometry get(QSizeF size, std::array<qreal, 4> radii, qreal shadow) {
		for (const auto &entry : _entries) {
			if (entry.valid && entry.size == size && entry.radii == radii
				&& entry.shadow == shadow) return entry.geometry;
		}
		auto geometry = BubbleGeometry{ BubblePath(QRectF(QPointF(), size), radii), {} };
		if (shadow > 0) {
			geometry.shadow = geometry.body.translated(0., shadow)
				.subtracted(geometry.body);
		}
		_entries[_next++ % _entries.size()] = { true, size, radii, shadow, geometry };
		++_renders;
		return geometry;
	}
	quint64 renders() const { return _renders; }
private:
	struct Entry {
		bool valid = false;
		QSizeF size;
		std::array<qreal, 4> radii{};
		qreal shadow = 0;
		BubbleGeometry geometry;
	};
	std::array<Entry, 32> _entries;
	size_t _next = 0;
	quint64 _renders = 0;
};

inline void DrawCover(QPainter &p, const QRectF &target, const QImage &image) {
	if (image.isNull() || target.isEmpty()) return;
	const auto scale = std::max(target.width() / image.width(),
		target.height() / image.height());
	const auto w = target.width() / scale, h = target.height() / scale;
	const auto source = QRectF((image.width() - w) / 2,
		(image.height() - h) / 2, w, h);
	p.save();
	p.setRenderHint(QPainter::SmoothPixmapTransform);
	p.drawImage(target, image, source);
	p.restore();
}

inline QImage RenderSurface(const ThemeConfig &c, QColor base,
		const QImage &photo, QSize pixels) {
	// Bound memory even on very wide HiDPI windows.
	pixels = QSize(qBound(1, pixels.width(), 1536),
		qBound(1, pixels.height(), 1536));
	auto image = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
	if (image.isNull()) return {};
	base.setAlpha(255);
	image.fill(base);
	auto p = QPainter(&image);
	const auto rect = QRectF(QPointF(), QSizeF(pixels));
	if (!photo.isNull()) {
		// Downsample/upsample once per cache miss, not once per widget paint.
		// This is an inexpensive blur approximation of the LOCAL photograph.
		const auto blur = qBound(0, c.blur, 40);
		if (blur > 0) {
			const auto divisor = 1 + blur / 2;
			const auto smallSize = QSize(std::max(1, pixels.width() / divisor),
				std::max(1, pixels.height() / divisor));
			auto small = QImage(smallSize, QImage::Format_ARGB32_Premultiplied);
			small.fill(base);
			{
				auto q = QPainter(&small);
				DrawCover(q, QRectF(QPointF(), QSizeF(smallSize)), photo);
			}
			p.setRenderHint(QPainter::SmoothPixmapTransform);
			p.drawImage(rect, small);
		} else {
			DrawCover(p, rect, photo);
		}
		auto tint = base;
		// Keep text on opaque widgets legible. The opacity refers to the
		// tint over local wallpaper, never to the native OS window.
		tint.setAlpha(HasStyle(c) ? qRound(2.55 * std::max(65, c.opacity))
			: (c.opacity == 100 ? 180 : qRound(2.55 * std::max(65, c.opacity))));
		p.fillRect(rect, tint);
	}
	if (!HasStyle(c)) {
		p.end();
		return image;
	}

	const auto light = Luminance(base) > .45;
	const auto sheen = light ? QColor(Qt::white) : QColor(180, 210, 255);
	const auto accent = c.accent;
	const auto layer = [&](QColor color, int alpha) {
		color.setAlpha(alpha);
		return color;
	};
	const auto intensity = 100 - qBound(15, c.opacity, 100);
	auto gradient = QLinearGradient(0., 0., 0., rect.height());
	switch (c.style) {
	case VisualStyle::Default: break;
	case VisualStyle::Windows10:
		gradient.setColorAt(0., layer(accent, 25 + intensity / 6));
		gradient.setColorAt(1., layer(accent, 10));
		break;
	case VisualStyle::Windows7:
		gradient.setColorAt(0., layer(Mix(accent, sheen, .7), 65));
		gradient.setColorAt(.46, layer(sheen, 36));
		gradient.setColorAt(.50, layer(accent, 45 + intensity / 4));
		gradient.setColorAt(1., layer(accent, 25));
		break;
	case VisualStyle::LiquidGlass:
		gradient.setColorAt(0., layer(sheen, 38 + intensity / 3));
		gradient.setColorAt(.42, layer(accent, 16));
		gradient.setColorAt(1., layer(accent, 34 + intensity / 4));
		break;
	}
	p.fillRect(rect, gradient);
	p.end();
	return image;
}

// One bounded texture per surface role. Key includes logical size even when
// the physical allocation is capped, palette color, image identity and theme
// revision. QBrush shares the cached image; no per-row allocation.
class SurfaceCache {
public:
	QBrush brush(const ThemeConfig &c, quint64 revision, const QBrush &base,
			const QImage &photo, QSize logical, qreal dpr) {
		if ((!HasStyle(c) && photo.isNull()) || logical.isEmpty()) {
			clear();
			return base;
		}
		const auto pixels = QSize(qBound(1, qRound(logical.width() * dpr), 1536),
			qBound(1, qRound(logical.height() * dpr), 1536));
		const auto tint = base.color();
		const auto imageKey = photo.cacheKey();
		if (!_valid || _revision != revision || _logical != logical
			|| _pixels != pixels || _tint != tint || _imageKey != imageKey) {
			auto image = RenderSurface(c, tint, photo, pixels);
			if (image.isNull()) return base;
			_brush = QBrush(image);
			_brush.setColor(tint);
			_brush.setTransform(QTransform::fromScale(
				qreal(logical.width()) / pixels.width(),
				qreal(logical.height()) / pixels.height()));
			_revision = revision;
			_logical = logical;
			_pixels = pixels;
			_tint = tint;
			_imageKey = imageKey;
			_valid = true;
			++_renders;
		}
		return _brush;
	}
	void clear() {
		_valid = false;
		_brush = QBrush();
	}
	quint64 renders() const { return _renders; }
private:
	bool _valid = false;
	quint64 _revision = 0, _renders = 0;
	qint64 _imageKey = 0;
	QSize _logical, _pixels;
	QColor _tint;
	QBrush _brush;
};

inline QBrush PanelBrush(SurfaceCache &cache, const ThemeConfig &config,
		quint64 revision, QBrush base, QColor foreground, QColor requested,
		const QImage &photo, QSize logical, qreal dpr) {
	if (requested.isValid()) {
		base = QBrush(PanelColor(base.color(), requested, foreground));
		if (photo.isNull()) {
			cache.clear();
			return base;
		}
	}
	return cache.brush(config, revision, base, photo, logical, dpr);
}

} // namespace Oxygen::Material
