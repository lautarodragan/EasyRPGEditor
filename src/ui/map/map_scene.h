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

#include <QGraphicsScene>
#include <QGraphicsLineItem>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsPixmapItem>
#include <QGraphicsView>
#include <QMap>
#include <QMenu>
#include <QUndoStack>
#include <QTreeWidgetItem>
#include <memory>
#include <lcf/rpg/map.h>
#include <lcf/rpg/mapinfo.h>
#include "core.h"

class ProjectData;

class MapScene : public QGraphicsScene
{
	Q_OBJECT
public:
	explicit MapScene(ProjectData& project, int id, QGraphicsView *view, QObject *parent = nullptr);
	~MapScene();

	void Init();
	float scale() const;
	void selectTile(int x, int y);
	void centerOnTile(int x, int y);
	void setScale(float scale);
	QString mapName() const;
	bool isModified() const;
	int id() const;
	int chipsetId() const;
	void setLayerData(Core::Layer layer, std::vector<short> data);
	void setEventData(int id, const lcf::rpg::Event &data);
	QMap<int, lcf::rpg::Event *> *mapEvents();
	/** The map with the unsaved changes */
	const lcf::rpg::Map& map() const;
	/** Opens the event dialog, page and line (1-based) select a command when not 0 */
	void editEvent(int event_id, int page = 0, int line = 0);
	/** The selected tile, else the tile in the middle of the view: where the editor is, for the history */
	QPoint locationTile() const;
	/** Replaces the event with the same ID, with undo, false when it's not on the map */
	bool applyEvent(const lcf::rpg::Event& event);
	void editMapProperties(QTreeWidgetItem *item);

signals:

	void mapChanged();

	void mapSaved();

	void mapReverted();

	/** An event was added, changed or removed, e.g. by undo */
	void eventsChanged();

	/** A tile was selected on the event layer */
	void eventTileSelected(int x, int y);

public slots:
	void redrawMap();
	/** Redraws the visible part after scrolling, once per event loop iteration */
	void scheduleScrollRedraw();

	void onLayerChanged();

	void onToolChanged();

	void Save(bool properties_changed = false);

	void Load(bool revert = false);

	void undo();

private slots:
	void on_actionRunHere();

	void on_actionSetStartPosition();

	void on_actionNewEvent();

	void on_actionEditEvent();

	void on_actionCopyEvent();

	void on_actionCutEvent();

	void on_actionPasteEvent();

	void on_actionDeleteEvent();
	void on_actionCopyEventReference();
	void on_actionCopyEventAsText();

	void on_user_interaction();

	void on_view_V_Scroll();

	void on_view_H_Scroll();

protected:
	void mousePressEvent(QGraphicsSceneMouseEvent *event);
	void mouseMoveEvent(QGraphicsSceneMouseEvent *event);
	void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event);
	/** Draws the panorama behind the tiles, placed in the view as the game places it on screen */
	void drawBackground(QPainter *painter, const QRectF &rect) override;

private:
	int _x(int index);
	int _y(int index);
	int _index(int x, int y);
	void redrawTile(const Core::Layer &layer,
					const int &x,
					const int &y,
					const QRect &dest_rec);
	void stopDrawing();
	void stopSelecting();
	void updateArea(int x1, int y1, int x2, int y2);
	void redrawLayer(Core::Layer layer);
	void redrawVisibleLayers();
	/** Tiles of the map inside the view */
	QRect visibleTiles() const;
	/** Tiles drawn in the pixmap of each layer: the visible ones and a margin around them */
	QRect m_drawnTiles[2];
	void drawPen();
	void drawRect();
	void drawFill(int terrain_id, int x, int y);
	short bind(int x, int y);
	lcf::rpg::Event* getEventAt(int x, int y);
	int getFirstFreeId();
	void redrawPanorama();
	void redrawGrid();


	QMenu *m_eventMenu;
	/** "Go to" entries of the teleports of the event under the cursor, rebuilt for each menu */
	QList<QAction*> m_teleportActions;
	void addTeleportActions(const lcf::rpg::Event& event);
	QGraphicsPixmapItem *m_lowerpix;
	QGraphicsPixmapItem *m_upperpix;
	QGraphicsItemGroup* m_lines;
	QGraphicsRectItem* m_selectionTile;
	QUndoStack *m_undoStack;
	std::unique_ptr<lcf::rpg::Map> m_map;
	lcf::rpg::MapInfo n_mapInfo; //To store unsaved changes
	std::vector<short> m_lower;
	std::vector<short> m_upper;
	float m_scale;
	bool m_init = false;
	int s_tileSize;
	int cur_x;
	int cur_y;
	int fst_x;
	int fst_y;
	int lst_x;
	int lst_y;
	QGraphicsView* m_view;
	QPixmap m_panorama;
	bool m_drawing;
	bool m_cancelled;
	bool m_selecting;
	bool m_userInteraction = false;
	ProjectData& m_project;
	QAction* m_copyEventReferenceAction = nullptr;
	QAction* m_copyEventAsTextAction = nullptr;
	lcf::rpg::Event event_clipboard;
	bool event_clipboard_set = false;
	QList<QGraphicsItem*> grid_lines;
};

