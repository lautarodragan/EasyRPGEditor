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

#include <QPixmap>
#include <QPointer>
#include <QQuickPaintedItem>
#include <vector>
#include "project_data_gadget.h"
#include "json_view.h"

/**
 * Shows the tiles of a chipset and edits their passability and terrain.
 * The data is read from and written to jsonData (rooted at a Chipset).
 */
class ChipsetPaintedItem : public QQuickPaintedItem {
	Q_OBJECT
	QML_ELEMENT
	Q_PROPERTY(QString filename READ filename WRITE setFilename NOTIFY filenameChanged)
	Q_PROPERTY(ProjectDataGadget* projectData READ projectData WRITE setProjectData NOTIFY projectDataChanged)
	Q_PROPERTY(JsonView* jsonData READ jsonData WRITE setJsonData NOTIFY jsonDataChanged)
	Q_PROPERTY(int tileLayer READ tileLayer WRITE setTileLayer NOTIFY tileLayerChanged)
	Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)
	Q_PROPERTY(int terrainId READ terrainId WRITE setTerrainId NOTIFY terrainIdChanged)
	Q_PROPERTY(int tileSize READ tileSize WRITE setTileSize NOTIFY tileSizeChanged)

public:
	enum Layer { Lower = 0, Upper = 1 };
	Q_ENUM(Layer)

	enum Mode { Passability = 0, Directions = 1, Terrain = 2, Counter = 3 };
	Q_ENUM(Mode)

	enum Passable {
		Down = 0x01,
		Left = 0x02,
		Right = 0x04,
		Up = 0x08,
		Above = 0x10,
		Wall = 0x20,
		Counter_ = 0x40
	};

	static constexpr int lower_count = 162;
	static constexpr int upper_count = 144;
	static constexpr int columns = 6;

	explicit ChipsetPaintedItem(QQuickItem* parent = nullptr);

	QString filename() const { return m_filename; }
	void setFilename(const QString& filename);

	ProjectDataGadget* projectData() const { return m_projectData; }
	void setProjectData(ProjectDataGadget* projectData);

	JsonView* jsonData() const { return m_jsonData; }
	void setJsonData(JsonView* jsonData);

	int tileLayer() const { return m_layer; }
	void setTileLayer(int layer);

	int mode() const { return m_mode; }
	void setMode(int mode);

	int terrainId() const { return m_terrainId; }
	void setTerrainId(int terrainId);

	int tileSize() const { return m_tileSize; }
	void setTileSize(int tileSize);

	void paint(QPainter* painter) override;

signals:
	void filenameChanged();
	void projectDataChanged();
	void jsonDataChanged();
	void tileLayerChanged();
	void modeChanged();
	void terrainIdChanged();
	void tileSizeChanged();

protected:
	void mousePressEvent(QMouseEvent* event) override;

private:
	/** Top-left position of the tile in the chipset image (in 16px units) */
	static QPoint sourceTile(int layer, int index);

	int count() const;
	QString key(int index) const;
	void reloadImage();
	void reloadData();
	void updateSize();

	QString m_filename;
	ProjectDataGadget* m_projectData = nullptr;
	QPointer<JsonView> m_jsonData;
	int m_layer = Lower;
	int m_mode = Passability;
	int m_terrainId = 1;
	int m_tileSize = 32;

	QPixmap m_image;
	std::vector<int> m_lower;
	std::vector<int> m_upper;
	std::vector<int> m_terrain;
};
