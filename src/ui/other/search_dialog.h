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

#include <QDialog>
#include <atomic>
#include <memory>
#include <vector>
#include "project_search.h"

class ProjectData;
class MainWindow;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class QThread;

/**
 * Finds where switches, variables, items, common events and maps are used,
 * events by name and commands by text. A result opens where it was found.
 */
class SearchDialog : public QDialog
{
	Q_OBJECT

public:
	/**
	 * embedded: in the search panel of the main window (a dock), the
	 * inputs in one row. Else a window, e.g. on top of a dialog.
	 */
	SearchDialog(ProjectData& project, MainWindow& main_window, QWidget *parent = nullptr, bool embedded = false);
	~SearchDialog() override;

	/** Searches the whole project for the uses of the switch, variable, etc. */
	void findUsages(EventReferences::Kind kind, int id);
	/** Focuses the text or the target to search for */
	void focusInput();

protected:
	void showEvent(QShowEvent* event) override;
	void hideEvent(QHideEvent* event) override;
	void keyPressEvent(QKeyEvent* event) override;

private:
	enum Type {
		TypeSwitch,
		TypeVariable,
		TypeItem,
		TypeCommonEvent,
		TypeMap,
		TypeEventName,
		TypeText
	};

	enum Scope {
		ScopeProject,
		ScopeCurrentMap,
		ScopeCommonEvents,
		ScopeTroops
	};

	void refreshTargets();
	void updateInputs();
	/** The id typed or chosen in the target list, 0 when there is none */
	int targetId() const;
	void search();
	/** A map loaded by the loader thread, nullptr when it's open in the editor */
	void mapLoaded(int generation, int map_id, std::shared_ptr<const lcf::rpg::Map> map);
	/** The loader thread is done, searches the rest and shows the summary */
	void mapsDone(int generation);
	void addResults(std::vector<ProjectSearch::Result> results);
	void finishSearch();
	void resizeColumns();
	/** Stops the search and waits for the loader thread */
	void cancelSearch();
	void openResult(QTreeWidgetItem* item);
	const ProjectSearch::Result* resultOf(QTreeWidgetItem* item) const;
	/** Copies the references of the selected results, or of all */
	void copyReferences(bool all);
	void showContextMenu(const QPoint& pos);

	ProjectData& m_project;
	MainWindow& m_mainWindow;
	bool m_embedded = false;

	QComboBox* m_type;
	QComboBox* m_target;
	QLineEdit* m_text;
	QLabel* m_accessLabel;
	QComboBox* m_access;
	QComboBox* m_scope;
	QPushButton* m_searchButton;
	QTreeWidget* m_results;
	QLabel* m_status;

	std::vector<ProjectSearch::Result> m_found;
	bool m_searching = false;

	/** Searches each map as it arrives, in the UI thread (it uses the live database) */
	std::unique_ptr<ProjectSearch::Searcher> m_searcher;
	ProjectSearch::Query m_query;
	ProjectSearch::Scope m_searchScope;
	/** Loads and parses the map files, the slow part */
	std::unique_ptr<QThread> m_loader;
	/** Shared with the loader thread, which may outlive a search but not the dialog */
	std::shared_ptr<std::atomic_bool> m_stop;
	/** Results of older searches that are still queued are dropped */
	int m_generation = 0;
	int m_mapsDone = 0;
	int m_mapsTotal = 0;
};
