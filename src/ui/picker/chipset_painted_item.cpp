/*
 * This file is part of EasyRPG Editor.
 *
 * EasyRPG Editor is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Editor. If not, see <http://www.gnu.org/licenses/>.
 */

#include "chipset_painted_item.h"
#include <QBitmap>
#include <QPainter>
#include <QPainterPath>

ChipsetPaintedItem::ChipsetPaintedItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
	setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
	updateSize();
}

void ChipsetPaintedItem::setFilename(const QString& filename) {
	if (m_filename == filename) {
		return;
	}
	m_filename = filename;
	emit filenameChanged();
	reloadImage();
}

void ChipsetPaintedItem::setProjectData(ProjectDataGadget* projectData) {
	if (m_projectData == projectData) {
		return;
	}
	m_projectData = projectData;
	emit projectDataChanged();
	reloadImage();
}

void ChipsetPaintedItem::setJsonData(JsonView* jsonData) {
	if (m_jsonData == jsonData) {
		return;
	}
	if (m_jsonData) {
		disconnect(m_jsonData, nullptr, this, nullptr);
	}
	m_jsonData = jsonData;
	if (m_jsonData) {
		connect(m_jsonData, &JsonView::valueChanged, this, [this](QString ptr) {
			if (ptr.contains("passable_data") || ptr.contains("terrain_data")) {
				reloadData();
			}
		});
	}
	emit jsonDataChanged();
	reloadData();
}

void ChipsetPaintedItem::setTileLayer(int layer) {
	if (m_layer == layer) {
		return;
	}
	m_layer = layer;
	emit tileLayerChanged();
	updateSize();
	update();
}

void ChipsetPaintedItem::setMode(int mode) {
	if (m_mode == mode) {
		return;
	}
	m_mode = mode;
	emit modeChanged();
	update();
}

void ChipsetPaintedItem::setTerrainId(int terrainId) {
	if (m_terrainId == terrainId) {
		return;
	}
	m_terrainId = terrainId;
	emit terrainIdChanged();
}

void ChipsetPaintedItem::setTileSize(int tileSize) {
	if (m_tileSize == tileSize || tileSize <= 0) {
		return;
	}
	m_tileSize = tileSize;
	emit tileSizeChanged();
	updateSize();
	update();
}

QPoint ChipsetPaintedItem::sourceTile(int layer, int index) {
	if (layer == Upper) {
		// F tiles: lower half of the 4th column, then the 5th column
		if (index < 48) {
			return {18 + index % 6, 8 + index / 6};
		}
		index -= 48;
		return {24 + index % 6, index / 6};
	}

	switch (index) {
		case 0: return {0, 0}; // Water A
		case 1: return {3, 0}; // Water B
		case 2: return {0, 7}; // Deep water
		case 3: return {3, 4}; // Animated tiles
		case 4: return {4, 4};
		case 5: return {5, 4};
		default: break;
	}

	if (index < 18) {
		// Autotile blocks (3x4 tiles each), represented by their top-left tile
		static constexpr QPoint blocks[] = {
			{0, 8}, {3, 8}, {0, 12}, {3, 12},
			{6, 0}, {9, 0}, {6, 4}, {9, 4}, {6, 8}, {9, 8}, {6, 12}, {9, 12}
		};
		return blocks[index - 6];
	}

	// E tiles: the 3rd column, then the upper half of the 4th column
	index -= 18;
	if (index < 96) {
		return {12 + index % 6, index / 6};
	}
	index -= 96;
	return {18 + index % 6, index / 6};
}

int ChipsetPaintedItem::count() const {
	return m_layer == Upper ? upper_count : lower_count;
}

QString ChipsetPaintedItem::key(int index) const {
	return QString(m_layer == Upper ? "passable_data_upper/%1" : "passable_data_lower/%1").arg(index);
}

void ChipsetPaintedItem::reloadImage() {
	m_image = {};
	if (m_projectData && !m_filename.isEmpty()) {
		m_image = m_projectData->loadImage("ChipSet", m_filename);
		if (!m_image.isNull()) {
			QImage img = m_image.toImage();
			// The first palette entry is the transparent color
			QColor key = img.colorCount() > 0 ? QColor(img.color(0)) : QColor(img.pixel(288, 128));
			m_image.setMask(m_image.createMaskFromColor(key));
		}
	}
	update();
}

void ChipsetPaintedItem::reloadData() {
	m_lower.assign(lower_count, 0x0F);
	m_upper.assign(upper_count, 0x0F);
	m_terrain.assign(lower_count, 1);

	if (m_jsonData) {
		for (int i = 0; i < lower_count; ++i) {
			m_lower[i] = m_jsonData->num(QString("passable_data_lower/%1").arg(i));
			m_terrain[i] = m_jsonData->num(QString("terrain_data/%1").arg(i));
		}
		for (int i = 0; i < upper_count; ++i) {
			m_upper[i] = m_jsonData->num(QString("passable_data_upper/%1").arg(i));
		}
	}
	update();
}

void ChipsetPaintedItem::updateSize() {
	const int rows = (count() + columns - 1) / columns;
	setImplicitSize(columns * m_tileSize, rows * m_tileSize);
}

namespace {
	void drawOutlined(QPainter* p, const QPainterPath& path, const QColor& color, qreal width) {
		p->setBrush(Qt::NoBrush);
		p->setPen(QPen(Qt::black, width + 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p->drawPath(path);
		p->setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p->drawPath(path);
	}

	QPainterPath starPath(const QRectF& r) {
		QPainterPath path;
		const QPointF c = r.center();
		const qreal outer = r.width() / 2;
		const qreal inner = outer * 0.4;
		for (int i = 0; i < 10; ++i) {
			const qreal radius = (i % 2 == 0) ? outer : inner;
			const qreal angle = M_PI / 5 * i - M_PI / 2;
			const QPointF pt(c.x() + radius * std::cos(angle), c.y() + radius * std::sin(angle));
			if (i == 0) {
				path.moveTo(pt);
			} else {
				path.lineTo(pt);
			}
		}
		path.closeSubpath();
		return path;
	}
}

void ChipsetPaintedItem::paint(QPainter* painter) {
	const int ts = m_tileSize;
	const int n = count();
	const auto& passable = m_layer == Upper ? m_upper : m_lower;

	painter->setRenderHint(QPainter::Antialiasing, false);
	painter->setRenderHint(QPainter::SmoothPixmapTransform, false);

	for (int i = 0; i < n; ++i) {
		const QRectF dst((i % columns) * ts, (i / columns) * ts, ts, ts);
		painter->fillRect(dst, ((i / columns + i % columns) % 2) ? QColor(200, 200, 200) : QColor(230, 230, 230));
		if (!m_image.isNull()) {
			const QPoint src = sourceTile(m_layer, i) * 16;
			painter->drawPixmap(dst, m_image, QRectF(src, QSizeF(16, 16)));
		}
	}

	if (passable.empty()) {
		return;
	}

	painter->setRenderHint(QPainter::Antialiasing, true);
	const qreal pen = qMax(1.5, ts / 12.0);

	for (int i = 0; i < n; ++i) {
		const QRectF dst((i % columns) * ts, (i / columns) * ts, ts, ts);
		const QRectF sym = dst.adjusted(ts * 0.25, ts * 0.25, -ts * 0.25, -ts * 0.25);
		const int v = passable[i];

		switch (m_mode) {
			case Passability: {
				QPainterPath path;
				if (m_layer == Upper && (v & Above)) {
					path = starPath(dst.adjusted(ts * 0.2, ts * 0.2, -ts * 0.2, -ts * 0.2));
					drawOutlined(painter, path, QColor(255, 220, 0), pen);
				} else if ((v & 0x0F) == 0) {
					path.moveTo(sym.topLeft());
					path.lineTo(sym.bottomRight());
					path.moveTo(sym.topRight());
					path.lineTo(sym.bottomLeft());
					drawOutlined(painter, path, QColor(230, 40, 40), pen);
				} else {
					path.addEllipse(sym);
					drawOutlined(painter, path, QColor(60, 140, 255), pen);
				}
				break;
			}
			case Directions: {
				const QPointF c = dst.center();
				const qreal a = ts * 0.32;
				const qreal w = ts * 0.12;
				struct Dir { int bit; QPointF d; };
				const Dir dirs[] = { {Up, {0, -1}}, {Down, {0, 1}}, {Left, {-1, 0}}, {Right, {1, 0}} };
				for (const auto& dir : dirs) {
					const QPointF tip = c + dir.d * a;
					const QPointF base = c + dir.d * (a - w * 1.6);
					const QPointF perp(-dir.d.y() * w, dir.d.x() * w);
					QPainterPath path;
					if (v & dir.bit) {
						path.moveTo(tip);
						path.lineTo(base + perp);
						path.lineTo(base - perp);
						path.closeSubpath();
						drawOutlined(painter, path, Qt::white, pen * 0.6);
					} else {
						path.moveTo(base + perp * 0.8);
						path.lineTo(base - perp * 0.8);
						drawOutlined(painter, path, QColor(230, 40, 40), pen * 0.8);
					}
				}
				break;
			}
			case Terrain: {
				if (m_layer != Lower) {
					break;
				}
				QFont font = painter->font();
				font.setPixelSize(qMax(8, ts / 2));
				font.setBold(true);
				QPainterPath path;
				const QString text = QString::number(m_terrain[i]);
				const QFontMetricsF fm(font);
				const QPointF pos(dst.center().x() - fm.horizontalAdvance(text) / 2,
					dst.center().y() + (fm.ascent() - fm.descent()) / 2);
				path.addText(pos, font, text);
				painter->setPen(QPen(Qt::black, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
				painter->setBrush(Qt::NoBrush);
				painter->drawPath(path);
				painter->setPen(Qt::NoPen);
				painter->setBrush(m_terrain[i] == m_terrainId ? QColor(255, 220, 0) : Qt::white);
				painter->drawPath(path);
				break;
			}
			case Counter: {
				if (m_layer != Upper || !(v & Counter_)) {
					break;
				}
				QPainterPath path;
				path.addRect(sym);
				path.moveTo(sym.left(), sym.center().y());
				path.lineTo(sym.right(), sym.center().y());
				drawOutlined(painter, path, QColor(80, 220, 80), pen);
				break;
			}
			default:
				break;
		}
	}
}

void ChipsetPaintedItem::mousePressEvent(QMouseEvent* event) {
	const int ts = m_tileSize;
	const QPointF pos = event->position();
	const int col = static_cast<int>(pos.x()) / ts;
	const int row = static_cast<int>(pos.y()) / ts;
	const int i = row * columns + col;

	if (!m_jsonData || col < 0 || col >= columns || row < 0 || i >= count()) {
		return;
	}

	auto& passable = m_layer == Upper ? m_upper : m_lower;
	if (passable.empty()) {
		return;
	}

	int v = passable[i];

	switch (m_mode) {
		case Passability:
			if (event->button() != Qt::LeftButton) {
				return;
			}
			if (m_layer == Upper && (v & Above)) {
				v = (v & ~0x1F) | 0x0F; // ☆ -> O
			} else if ((v & 0x0F) == 0) {
				v = (m_layer == Upper) ? ((v & ~0x1F) | 0x1F) : ((v & ~0x1F) | 0x0F); // X -> ☆ / O
			} else {
				v &= ~0x1F; // O -> X
			}
			break;
		case Directions: {
			if (event->button() != Qt::LeftButton) {
				return;
			}
			const qreal dx = pos.x() - (col + 0.5) * ts;
			const qreal dy = pos.y() - (row + 0.5) * ts;
			if (std::abs(dx) < ts / 6.0 && std::abs(dy) < ts / 6.0) {
				// Center toggles all directions at once
				v = (v & 0x0F) == 0x0F ? (v & ~0x0F) : (v | 0x0F);
			} else if (std::abs(dx) > std::abs(dy)) {
				v ^= dx < 0 ? Left : Right;
			} else {
				v ^= dy < 0 ? Up : Down;
			}
			break;
		}
		case Terrain: {
			if (m_layer != Lower) {
				return;
			}
			if (event->button() == Qt::RightButton) {
				setTerrainId(m_terrain[i]);
				update();
				return;
			}
			if (m_terrain[i] != m_terrainId) {
				m_terrain[i] = m_terrainId;
				m_jsonData->set(QString("terrain_data/%1").arg(i), m_terrainId);
			}
			update();
			return;
		}
		case Counter:
			if (m_layer != Upper || event->button() != Qt::LeftButton) {
				return;
			}
			v ^= Counter_;
			break;
		default:
			return;
	}

	if (v != passable[i]) {
		passable[i] = v;
		m_jsonData->set(key(i), v);
	}
	update();
}
