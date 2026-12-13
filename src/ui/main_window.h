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

#include <QFile>
#include <QMainWindow>
#include <QLineEdit>
#include <QHash>
#include <QPointer>
#include <QSettings>
#include <QTreeWidgetItem>
#include <functional>
#include "ui/other/resource_manager_dialog.h"
#include "ui/database/database_dialog.h"
#include "ui/other/search_dialog.h"
#include "ui/map/map_scene.h"
#include "ui/common/palette_scene.h"
#include "ui/nav_location.h"

class EventsPanel;
class QDockWidget;
class QStackedWidget;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow(QWidget *parent = nullptr);
	~MainWindow();

	void LoadLastProject();
	void LoadProject(QString foldername);
	void ImportProject(const QDir& src_dir, QDir& target_dir, bool convert_xyz);

	MapScene *currentScene();
	void openScene(int mapID);
	void selectTile(int x, int y);

	/** The main window, for the dialogs that search or open maps */
	static MainWindow* instance();
	/** The scene of the map when it's open, else nullptr */
	MapScene* openedScene(int id) const;
	/** Shows where the switch, variable, item, common event or map is used */
	void findUsages(EventReferences::Kind kind, int id);
	/** Opens the map, selects the tile and scrolls to it, false when the map can't be opened */
	bool openMapAt(int map_id, int x, int y);
	/**
	 * Opens the map event, common event, troop or database entry of the result,
	 * origin is where Back returns, the open map when not valid
	 */
	void openSearchResult(const ProjectSearch::Result& result, const NavLocation& origin = {});

	/**
	 * Goes to target and remembers where the editor was for Back: origin, or
	 * the open map when origin is not valid. Call it once the dialogs are closed.
	 */
	void navigate(const NavLocation& target, const NavLocation& origin = {});
	/** Back (Alt+Left) and Forward (Alt+Right) */
	void navigateBack();
	void navigateForward();

	/** Shows the search panel (a dock under the map) */
	void showSearchPanel();
	/** Focuses the map view, e.g. on Escape in a panel */
	void focusMap();

private slots:
	void update_actions();

	void on_actionQuit_triggered();

	void on_actionPaletteToggle_triggered(bool checked);

	void on_actionMapTreeToggle_triggered(bool checked);

	void on_actionResourceManager_triggered();

	void on_actionDatabase_triggered();

	void on_actionDatabaseNew_triggered();

	void on_actionProjectNew_triggered();

	void on_actionProjectClose_triggered();

	void on_actionProjectOpen_triggered();

	void on_actionJukebox_triggered(bool disconnect = false);

	void on_actionLayerLower_triggered();

	void on_actionLayerUpper_triggered();

	void on_actionLayerEvents_triggered();

	void on_actionZoomIn_triggered();

	void on_actionZoomOut_triggered();

	void on_actionZoom100_triggered();

	void on_treeMap_itemDoubleClicked(QTreeWidgetItem *item, int column);

	void on_tabMap_tabCloseRequested(int index);

	void on_actionMapClose_triggered();

	void on_tabMap_currentChanged(int index);

	void on_actionProjectImport_triggered();

	void on_actionDebugRtpPath_triggered();

	void on_actionZoom_triggered();

	void on_actionDrawPen_triggered();

	void on_actionDrawRectangle_triggered();

	void on_actionDrawCircle_triggered();

	void on_actionDrawFill_triggered();

	void updateLayerActions();

	void updateToolActions();


	void on_actionPlayTest_triggered();

	void on_mapChanged();

	void on_mapUnchanged();

	void on_actionUndo_triggered();

	void on_actionMapSave_triggered();

	void on_actionMapRevert_triggered();

	void on_treeMap_currentItemChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous);

	void on_actionMapNew_triggered();

	void on_actionMapCopy_triggered();

	void on_actionMapPaste_triggered();

	void on_actionMapDelete_triggered();

	void on_actionMapProperties_triggered();

	void on_actionSearch_triggered();


	void on_actionAbout_triggered();

	void on_actionAboutQt_triggered();

private:
	void refreshIcons();
	QIcon themeIcon(const QString& name) const;
	void updateTreeIcon(QTreeWidgetItem* item);
	void setupMapFilter();
	/** "Find Teleports to This Map" */
	void setupMapTreeMenu();
	void filterMapTree(const QString& text);
	bool filterMapTreeItem(QTreeWidgetItem* item, const QString& text);
	void openFirstFilteredMap();
	bool mapMatchesFilter(QTreeWidgetItem* item, const QString& needle) const;
	void selectFilteredMap();
	void closeEvent(QCloseEvent *event);
	bool saveAll();
	bool removeDir(const QString & dirName, const QString &root);
	/** Opens the database dialog, setup shows an entry */
	void execDatabase(const std::function<void(DatabaseDialog&)>& setup);
	QGraphicsView *getView(int id);
	MapScene *getScene(int id);
	QGraphicsView *getTabView(int index);
	MapScene *getTabScene(int index);
	void removeView(int id);
	void removeMap(const int id);
	bool convertXYZtoPNG(QFile &xyz_file, QString out_path);
	void setupNavigation();
	/** The events panel, one page per open map */
	void setupEventsPanel();
	void setupSearchPanel();
	/**
	 * Alt+1..4: shows and focuses a panel, like the tool windows of an IDE.
	 * Hides it when it has the focus already.
	 */
	void setupPanelShortcuts();
	void togglePanel(QDockWidget* dock, const std::function<void()>& focus);
	EventsPanel* eventsPanel(int map_id) const { return m_eventPanels.value(map_id); }
	/** The open map and its selected tile */
	NavLocation currentLocation();
	/** Shows the location, false when it's gone (e.g. a deleted map) */
	bool goTo(const NavLocation& location);
	void updateNavigationActions();

	Ui::MainWindow *ui;
	ResourceManagerDialog *dlg_resource;
	DatabaseDialog *dlg_db;
	QSettings m_settings;
	PaletteScene *m_paletteScene;
	QMap<int,QGraphicsView*> m_views;
	QMap<int,QTreeWidgetItem*> m_treeItems;
	QPointer<QDialog> m_jukebox;
	QString m_copiedMap;
	int copiedMapId;
	SearchDialog *searchdialog = nullptr;
	QLineEdit* m_mapFilter = nullptr;
	/** Expanded state of the map tree before filtering, restored afterwards */
	QHash<QTreeWidgetItem*, bool> m_mapTreeExpanded;
	QDockWidget* m_eventsDock = nullptr;
	QDockWidget* m_searchDock = nullptr;
	QStackedWidget* m_eventsStack = nullptr;
	QWidget* m_noEvents = nullptr;
	QMap<int, EventsPanel*> m_eventPanels;
	QList<NavLocation> m_back;
	QList<NavLocation> m_forward;
	QAction* m_actionBack = nullptr;
	QAction* m_actionForward = nullptr;
};


