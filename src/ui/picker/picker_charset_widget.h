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

#pragma once

#include <QWidget>
#include <lcf/rpg/actor.h>
#include "picker_child_widget.h"

class QGraphicsScene;
class QGraphicsRectItem;
class QGraphicsPixmapItem;

class PickerCharsetWidget : public PickerChildWidget {
	Q_OBJECT
public:
	PickerCharsetWidget(int index, QWidget* parent = nullptr) : PickerChildWidget(parent), m_index(index) {}

	void clicked(const QPointF& pos) override;

	void imageChanged(QPixmap image) override;

	int index() const {
		return m_index;
	}

	/**
	 * Shows the whole CharSet instead of one frame per character, to choose
	 * a frame: the character (index), its direction and its pose, like the
	 * graphic of an event page.
	 */
	void setFrameSelection(int direction, int pattern);

	int direction() const {
		return m_direction;
	}

	int pattern() const {
		return m_pattern;
	}

	/** With frame selection and no CharSet: the upper layer tile of the chipset (0-143) */
	void setTileIndex(int tile);

	int tileIndex() const {
		return m_tile;
	}

private:
	void updateRect();

	int m_index;
	bool m_frame_selection = false;
	int m_direction = 0;
	int m_pattern = 0;
	/** Showing the chipset tiles instead of a CharSet */
	bool m_tiles = false;
	int m_tile = 0;
	QGraphicsRectItem* m_rect = nullptr;
	QGraphicsPixmapItem* m_pixmap = nullptr;
};
