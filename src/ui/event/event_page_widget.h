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
#include <QHash>
#include <QIcon>
#include <functional>
#include <QMargins>
#include "ui/nav_location.h"
#include <lcf/rpg/eventpage.h>
#include <QGraphicsPixmapItem>
#include <QGraphicsOpacityEffect>
#include <QGraphicsScene>
#include <lcf/rpg/eventcommand.h>
#include <lcf/rpg/database.h>
#include "ui/viewer/charset_graphics_item.h"
#include <QProgressBar>
#include <QLabel>

class ProjectData;

namespace Ui {
class QEventWidget;
}

/**
 * The settings of a page, other than the commands, in two columns or, when
 * narrower than that, one.
 */
class PageSettingsWidget : public QWidget
{
public:
	struct Cell {
		QWidget* widget = nullptr;
		int row = 0;
		int column = 0;
		int rows = 1;
		int columns = 1;
	};
	/** Cells as in the grid of two columns, read in rows for one */
	explicit PageSettingsWidget(std::vector<Cell> cells);

	/** Room beyond the minimum that two columns need */
	void setSpare(int spare);

	/** Shows one widget in two columns, the other in one */
	void addAlternative(QWidget* two_columns, QWidget* one_column);

	QSize minimumSizeHint() const override;
	bool eventFilter(QObject* watched, QEvent* event) override;
	int oneColumnWidth() const;
	int twoColumnsWidth() const;

protected:
	void resizeEvent(QResizeEvent* event) override;
	void showEvent(QShowEvent* event) override;

private:
	void arrange(bool two_columns);
	/** Two columns or one, for the width */
	void reflow();
	bool m_settled = false;
	int m_spare = 0;

	std::vector<Cell> m_cells;
	bool m_twoColumns = true;
	int m_twoColumnsWidth = 0;
	/** Of the boxes in two columns, one column has none */
	QHash<class QGroupBox*, QMargins> m_margins;
	std::vector<std::pair<QWidget*, QWidget*>> m_alternatives;
};

class EventPageWidget : public QWidget
{
	Q_OBJECT

public:
	explicit EventPageWidget(ProjectData& project, QWidget *parent = nullptr);
	~EventPageWidget() override;

	lcf::rpg::EventPage *eventPage() const;
	void setEventPage(lcf::rpg::EventPage *eventPage);
	/** See EventCommandsWidget::setContext */
	void setContext(const QString& context, const NavLocation& origin = {});

	/** Selects the command at index (0-based) */
	void selectCommand(int index);

	/**
	 * Wide, settings beside the commands. Narrow (events panel), a line that
	 * sums the settings up and unfolds them above the commands.
	 */
	void setAdaptive();

	/** How much taller the settings would show without scrolling */
	int settingsHeightMissing() const;

	/** Settings beside the commands (wide) or above them, folded (narrow) */
	void setWideLayout(bool wide);

	/** Switch the layout of the events panel at these widths, apart to not flicker */
	static constexpr int WideFrom = 860;
	static constexpr int NarrowBelow = 820;

	/** e.g. "Touched · Below Hero · S[0039:leitergehen] ON" */
	static QString summary(const ProjectData& project, const lcf::rpg::EventPage& page);

protected:
	void resizeEvent(QResizeEvent* event) override;
	void showEvent(QShowEvent* event) override;

private slots:
	void on_comboMoveType_currentIndexChanged(int index);

	void on_checkVar_toggled(bool checked);

	void on_checkTransparent_toggled(bool checked);

	void on_spinTimerAMin_valueChanged(int arg1);

	void on_spinTimerASec_valueChanged(int arg1);

	void on_spinTimerBMin_valueChanged(int arg1);

	void on_spinTimerBSec_valueChanged(int arg1);

	void on_pushSetSprite_clicked();

	void on_pushMovePattern_clicked();

private:

	void updateGraphic();
	/** Puts the settings and the commands side by side or one above the other */
	void arrange(bool wide);
	void setExpanded(bool expanded);
	void updateSummary();

	/** Radio buttons for the items of a list, shown in one column */
	void addOptions(class QComboBox* combo, const std::vector<std::pair<QString, QIcon>>& options);

	/** Splitter sizes: the saved commands height, or two columns of settings */
	void restoreSizes();

	/** -1 until setAdaptive(), else 0 narrow, 1 wide */
	int m_wideMode = -1;
	bool m_expanded = false;
	class QPushButton* m_summary = nullptr;
	class QScrollArea* m_scroll = nullptr;
	PageSettingsWidget* m_settings = nullptr;
	std::vector<std::function<void()>> m_optionSyncs;
	class QSplitter* m_splitter = nullptr;

	Ui::QEventWidget *ui;
	ProjectData& m_project;
	lcf::rpg::EventPage *m_eventPage = nullptr;
	QGraphicsPixmapItem *m_tileItem = nullptr;
	CharSetGraphicsItem *m_charaItem = nullptr;
	QGraphicsScene *m_scene = nullptr;
	QGraphicsOpacityEffect *m_effect = nullptr;
};

