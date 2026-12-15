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
#include <lcf/rpg/event.h>
#include <lcf/rpg/database.h>

class ProjectData;

namespace Ui {
class EventDialog;
}

class EventDialog : public QDialog
{
	Q_OBJECT

public:
	explicit EventDialog(ProjectData& project, QWidget *parent = nullptr);
	~EventDialog();

	/**
	 * location: where the event is, see EventCommandsWidget::setContext
	 * page, line: 1-based, the command to select when not 0
	 */
	static int edit(QWidget *parent, lcf::rpg::Event& event, ProjectData& project, const QString& location = {},
		int page = 0, int line = 0, int map_id = 0);

	/**
	 * Closes the dialog to go somewhere else, asks first whether to apply
	 * the changes. False when the user cancels.
	 */
	bool closeForNavigation();

	static bool equalEvents(const lcf::rpg::Event &e1,
							const lcf::rpg::Event &e2);

	lcf::rpg::Event getEvent() const;
	void setEvent(lcf::rpg::Event& event);

	/**
	 * For the events panel of a map: a widget without the dialog buttons,
	 * the pages in the compact layout
	 */
	void setEmbedded();
	/** Where the event is, see EventCommandsWidget::setContext, and its map (for the history) */
	void setLocation(const QString& location, int map_id);
	/** The event with the changes, applied or not */
	lcf::rpg::Event currentEvent() const;
	/** Changes since setEvent() or the last Apply */
	bool isModified() const;
	/** The changes are the event now, e.g. once they're saved elsewhere */
	void markApplied();
	/** page, line: 1-based, the command to select when not 0 */
	void selectPage(int page, int line);

private slots:
	void apply();

	void ok();

	void on_pushNewPage_clicked();

	void on_pushCopyPage_clicked();

	void on_pushPastePage_clicked();

	void on_pushDeletePage_clicked();

private:
	Ui::EventDialog *ui;
	lcf::rpg::Event m_event;
	lcf::rpg::Event r_event;
	lcf::rpg::Event a_event;
	int lst_result;
	ProjectData& m_project;
	QString m_location;
	bool m_embedded = false;
	/** The map of the event, for Back after "Go to Map" */
	int m_map_id = 0;
	lcf::rpg::EventPage event_page_clipboard;

	void refreshEventPageTabs();
	/** Embedded: the numbers that stand in for the tabs */
	void refreshPageBar();
	QWidget* m_pageBar = nullptr;
	class QButtonGroup* m_pageButtons = nullptr;
	/** Embedded: the layout of the pages follows the width, the same for all (a hidden page counts for the size too) */
	void resizeEvent(QResizeEvent* event) override;
	void showEvent(QShowEvent* event) override;
	bool m_wideLayout = false;
	/** The modal dialog grew to fit the settings */
	bool m_fitted = false;
};
