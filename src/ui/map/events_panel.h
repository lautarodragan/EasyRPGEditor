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
#include "ui/nav_location.h"

class ProjectData;
class MapScene;
class EventDialog;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * The events of one map, next to it: the list of events (to find e.g. the
 * autostart and parallel ones) and the event selected in the list or on the
 * map, edited in place. The changes are kept until applied, also while
 * other maps are shown.
 */
class EventsPanel : public QWidget {
	Q_OBJECT

public:
	EventsPanel(ProjectData& project, MapScene& scene, QWidget* parent = nullptr);

	/**
	 * Edits the event, page and line (1-based) select a command when not 0.
	 * Asks first about the changes to another event. False when cancelled
	 * or the event isn't on the map.
	 */
	bool showEvent(int id, int page = 0, int line = 0);
	/** The event being edited, 0 for none */
	int eventId() const { return m_eventId; }
	/** Changes to the event that aren't applied to the map */
	bool hasPendingChanges() const;
	/** Asks whether to apply or discard the changes, false for Cancel */
	bool confirmPendingChanges();
	/** Applies the changes to the map, with undo */
	void apply();
	/** Drops the changes, the event as it is on the map */
	void discardChanges();
	/** Focuses the list of events */
	void focusList();
	/** The selected command, for the history */
	NavLocation location() const;

private:
	void refreshList();
	void applyFilter();
	void onEventsChanged();
	void onTileSelected(int x, int y);
	void onCurrentItemChanged(QTreeWidgetItem* current);
	void selectInList(int id);
	/** Loads the event again from the map, on the same page and command */
	void reload();
	void clearEditor();
	void updateState();

	ProjectData& m_project;
	MapScene& m_scene;
	int m_eventId = 0;
	bool m_updating = false;
	bool m_applying = false;

	QLineEdit* m_filter = nullptr;
	QComboBox* m_triggerFilter = nullptr;
	QTreeWidget* m_list = nullptr;
	QLabel* m_title = nullptr;
	QLabel* m_empty = nullptr;
	QPushButton* m_apply = nullptr;
	QPushButton* m_revert = nullptr;
	EventDialog* m_editor = nullptr;
};
