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

#include "picker_charset_widget.h"
#include "ui/viewer/rpg_graphics_view.h"
#include "core.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QBitmap>
#include <QImage>
#include <QPainter>
#include <algorithm>

namespace {
// Like the game: the first palette color of a CharSet is transparent
QPixmap withTransparency(const QPixmap& charset) {
	QImage image = charset.toImage();
	if (image.isNull()) {
		return charset;
	}
	QPixmap result = charset;
	QColor keycolor = image.colorCount() > 0 ? QColor(image.color(0)) : QColor(image.pixel(0, 0));
	result.setMask(result.createMaskFromColor(keycolor));
	return result;
}
}

void PickerCharsetWidget::setFrameSelection(int direction, int pattern) {
	m_frame_selection = true;
	m_direction = std::clamp(direction, 0, 3);
	m_pattern = std::clamp(pattern, 0, 2);
}

namespace {
	// The 144 upper layer tiles as the chipset has them: two blocks of 6x12
	constexpr int kTiles = 144;
	QPoint tilePos(int tile) {
		return QPoint((tile / 72) * 6 + tile % 6, (tile % 72) / 6) * 16;
	}
}

void PickerCharsetWidget::setTileIndex(int tile) {
	m_tile = std::clamp(tile, 0, kTiles - 1);
}

void PickerCharsetWidget::clicked(const QPointF& pos) {
	if (m_tiles) {
		const int c = static_cast<int>(pos.x() / 16);
		const int r = static_cast<int>(pos.y() / 16);
		if (pos.x() < 0 || pos.y() < 0 || c >= 12 || r >= 12) {
			return;
		}
		m_tile = (c / 6) * 72 + r * 6 + c % 6;
		updateRect();
		return;
	}
	int x = static_cast<int>(pos.x() / 24);
	int y = static_cast<int>(pos.y() / 32);
	if (m_frame_selection) {
		// 4x2 characters of 3 poses x 4 directions each
		if (x < 0 || x >= 12 || y < 0 || y >= 8) {
			return;
		}
		m_index = (y / 4) * 4 + x / 3;
		m_pattern = x % 3;
		m_direction = y % 4;
	} else {
		m_index = y * 4 + x;
	}
	updateRect();
}

void PickerCharsetWidget::imageChanged(QPixmap image) {
	if (m_frame_selection) {
		if (!m_pixmap) {
			m_view->setMinimumSize(288 * 2 + 4, 256 * 2 + 4);
			m_view->setMaximumSize(288 * 2 + 4, 256 * 2 + 4);
			m_view->scale(2.0, 2.0);
			m_pixmap = new QGraphicsPixmapItem();
		}
		m_tiles = image.isNull();
		if (m_tiles) {
			// No CharSet: an upper layer tile of the map's chipset
			QPixmap tiles(12 * 16, 12 * 16);
			tiles.fill(Qt::transparent);
			core().beginPainting(tiles);
			for (int tile = 0; tile < kTiles; ++tile) {
				core().renderTile(static_cast<short>(10000 + tile), QRect(tilePos(tile), QSize(16, 16)));
			}
			core().endPainting();
			m_pixmap->setPixmap(tiles);
		} else {
			m_pixmap->setPixmap(withTransparency(image));
		}
		m_view->setItem(m_pixmap);
		updateRect();
		return;
	}

	if (!m_pixmap) {
		m_view->setMinimumSize(196, 132);
		m_view->setMaximumSize(196, 132);
		m_view->scale(2.0, 2.0);
		m_pixmap = new QGraphicsPixmapItem();
	}

	QPixmap new_image(24 * 4, 32 * 2);
	new_image.fill(Qt::transparent);
	image = withTransparency(image);

	QPainter* paint = new QPainter(&new_image);

	for (int i = 0; i < 8; ++i) {
		int src_x = 24 + ((i % 4) * 24 * 3);
		int src_y = 2 * 32;
		if (i >= 4) {
			src_y = 6 * 32;
		}

		int target_x = (i % 4) * 24;
		int target_y = i >= 4 ? 32 : 0;
		paint->drawPixmap(QRectF(target_x, target_y, 24, 32), image, QRectF(src_x, src_y, 24, 32));
	}
	delete paint;

	m_pixmap->setPixmap(new_image);
	m_view->setItem(m_pixmap);
	updateRect();
}

void PickerCharsetWidget::updateRect() {
	if (!m_rect) {
		// Black and white, to be seen on any background
		m_rect = new QGraphicsRectItem();
		QPen outer(Qt::black);
		outer.setWidth(3);
		outer.setCosmetic(true);
		m_rect->setPen(outer);
		auto* inner = new QGraphicsRectItem(m_rect);
		QPen innerPen(Qt::white);
		innerPen.setWidth(1);
		innerPen.setCosmetic(true);
		inner->setPen(innerPen);

		m_view->scene()->addItem(m_rect);
	}

	QRect rect = {
		(m_index % 4) * 24,
		m_index / 4 * 32,
		24,
		32
	};
	if (m_tiles) {
		rect = QRect(tilePos(m_tile), QSize(16, 16));
	} else if (m_frame_selection) {
		rect.moveTo((m_index % 4) * 72 + m_pattern * 24, (m_index / 4) * 128 + m_direction * 32);
	}

	m_rect->setRect(rect);
	for (auto* child : m_rect->childItems()) {
		static_cast<QGraphicsRectItem*>(child)->setRect(rect);
	}
}
