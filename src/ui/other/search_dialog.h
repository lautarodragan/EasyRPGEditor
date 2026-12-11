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

/**
 * Finds where switches, variables, items, common events and maps are used,
 * events by name and commands by text. A result opens where it was found.
 */
class SearchDialog : public QDialog
{
	Q_OBJECT

public:
	SearchDialog(ProjectData& project, MainWindow& main_window, QWidget *parent = nullptr);

	/** Searches the whole project for the uses of the switch, variable, etc. */
	void findUsages(EventReferences::Kind kind, int id);

protected:
	void showEvent(QShowEvent* event) override;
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
	void openResult(QTreeWidgetItem* item);
	const ProjectSearch::Result* resultOf(QTreeWidgetItem* item) const;
	/** Copies the references of the selected results, or of all */
	void copyReferences(bool all);
	void showContextMenu(const QPoint& pos);

	ProjectData& m_project;
	MainWindow& m_mainWindow;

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
	bool m_stop = false;
};
