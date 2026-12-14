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

#include "event_page_widget.h"
#include "move_route_dialog.h"
#include "ui/picker/picker_charset_widget.h"
#include "ui/picker/picker_dialog.h"
#include "defines.h"
#include "ui_event_page_widget.h"
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QGridLayout>
#include <QScrollArea>
#include <QSplitter>
#include <QSettings>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>
#include "model/project_data.h"
#include "core.h"
#include "stringizer.h"
#include "ui/commands/all_commands.h"
#include "common/dbstring.h"
#include "common/lcf_widget_binding.h"

EventPageWidget::EventPageWidget(ProjectData& project, QWidget *parent) :
	QWidget(parent),
	ui(new Ui::QEventWidget),
	m_project(project)
{
	ui->setupUi(this);

	ui->comboVarOperation->addItem(tr("Equal to") + " (==)", lcf::rpg::EventPageCondition::Comparison_equal);
	ui->comboVarOperation->addItem(tr("Greater or equal to") + " (>=)", lcf::rpg::EventPageCondition::Comparison_greater_equal);
	ui->comboVarOperation->addItem(tr("Lesser or equal to") + " (<=)", lcf::rpg::EventPageCondition::Comparison_less_equal);
	ui->comboVarOperation->addItem(tr("Greater than") + " (>)", lcf::rpg::EventPageCondition::Comparison_greater);
	ui->comboVarOperation->addItem(tr("Lesser than") + " (<)", lcf::rpg::EventPageCondition::Comparison_less);
	ui->comboVarOperation->addItem(tr("Not equal to") + " (!=)", lcf::rpg::EventPageCondition::Comparison_not_equal);
	ui->comboVarOperation->setCurrentIndex(1);

	ui->comboMoveType->addItem(tr("Stationary"), lcf::rpg::EventPage::MoveType_stationary);
	ui->comboMoveType->addItem(tr("Random"), lcf::rpg::EventPage::MoveType_random);
	ui->comboMoveType->addItem(tr("Vertical"), lcf::rpg::EventPage::MoveType_vertical);
	ui->comboMoveType->addItem(tr("Horizontal"), lcf::rpg::EventPage::MoveType_horizontal);
	ui->comboMoveType->addItem(tr("Toward Hero"), lcf::rpg::EventPage::MoveType_toward);
	ui->comboMoveType->addItem(tr("Away from Hero"), lcf::rpg::EventPage::MoveType_away);
	ui->comboMoveType->addItem(tr("Custom Pattern"), lcf::rpg::EventPage::MoveType_custom);

	for (int i = 1; i <= 8; i++) {
		ui->comboMoveFrequency->addItem(QString("%1").arg(i), i);
	}
	ui->comboMoveFrequency->setCurrentIndex(2);

	ui->comboCondition->addItem(tr("Action Key"), lcf::rpg::EventPage::Trigger_action);
	ui->comboCondition->addItem(tr("Touched by Hero"), lcf::rpg::EventPage::Trigger_touched);
	ui->comboCondition->addItem(tr("Collision with Hero"), lcf::rpg::EventPage::Trigger_collision);
	ui->comboCondition->addItem(tr("AutoStart"), lcf::rpg::EventPage::Trigger_auto_start);
	ui->comboCondition->addItem(tr("Parallel Process"), lcf::rpg::EventPage::Trigger_parallel);

	ui->comboLayer->addItem(tr("Below Hero"), lcf::rpg::EventPage::Layers_below);
	ui->comboLayer->addItem(tr("Same as Hero"), lcf::rpg::EventPage::Layers_same);
	ui->comboLayer->addItem(tr("Above Hero"), lcf::rpg::EventPage::Layers_above);

	ui->comboAnimationType->addItem(tr("Non-Continuous"), lcf::rpg::EventPage::AnimType_non_continuous);
	ui->comboAnimationType->addItem(tr("Continuous"), lcf::rpg::EventPage::AnimType_continuous);
	ui->comboAnimationType->addItem(tr("Fixed Dir/Non-Continuous"), lcf::rpg::EventPage::AnimType_fixed_non_continuous);
	ui->comboAnimationType->addItem(tr("Fixed Dir/Continuous"), lcf::rpg::EventPage::AnimType_fixed_continuous);
	ui->comboAnimationType->addItem(tr("Fixed Graphic"), lcf::rpg::EventPage::AnimType_fixed_graphic);
	ui->comboAnimationType->addItem(tr("Spin Around"), lcf::rpg::EventPage::AnimType_spin);

	ui->comboMoveSpeed->addItem(tr("1: (1/8) Normal"), lcf::rpg::EventPage::MoveSpeed_eighth);
	ui->comboMoveSpeed->addItem(tr("2: (1/4) Normal"), lcf::rpg::EventPage::MoveSpeed_quarter);
	ui->comboMoveSpeed->addItem(tr("3: (1/2) Normal"), lcf::rpg::EventPage::MoveSpeed_half);
	ui->comboMoveSpeed->addItem(tr("4: Normal"), lcf::rpg::EventPage::MoveSpeed_normal);
	ui->comboMoveSpeed->addItem(tr("5: Normal x 2"), lcf::rpg::EventPage::MoveSpeed_double);
	ui->comboMoveSpeed->addItem(tr("6: Normal x 4"), lcf::rpg::EventPage::MoveSpeed_fourfold);
	ui->comboMoveSpeed->setCurrentIndex(2);

	m_charaItem = new CharSetGraphicsItem(project);
	m_tileItem = new QGraphicsPixmapItem();
	m_scene = new QGraphicsScene(this);
	m_effect = new QGraphicsOpacityEffect(this);
	m_charaItem->setGraphicsEffect(m_effect);
	m_tileItem->setGraphicsEffect(new QGraphicsOpacityEffect(m_effect));
	connect(m_effect,
			SIGNAL(enabledChanged(bool)),
			m_tileItem->graphicsEffect(),
			SLOT(setEnabled(bool)));
	m_charaItem->setScale(2.0);
	m_tileItem->setScale(2.0);
	m_scene->addItem(m_charaItem);
	m_scene->addItem(m_tileItem);
	m_scene->setBackgroundBrush(QBrush(QPixmap(":/embedded/share/old_grid.png")));
	ui->graphicsSprite->setScene(m_scene);

	ui->comboSwitchA->makeModel(project);
	ui->comboSwitchB->makeModel(project);
	ui->comboVariable->makeModel(project);
	ui->comboItem->makeModel(project);
	ui->comboHero->makeModel(project);

	LcfWidgetBinding::connect<bool>(this, ui->checkSwitchA);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboSwitchA);
	LcfWidgetBinding::connect<bool>(this, ui->checkSwitchB);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboSwitchB);
	LcfWidgetBinding::connect<bool>(this, ui->checkVar);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboVariable);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboVarOperation);
	LcfWidgetBinding::connect<int32_t>(this, ui->spinVarValue);
	LcfWidgetBinding::connect<bool>(this, ui->checkItem);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboItem);
	LcfWidgetBinding::connect<bool>(this, ui->checkHero);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboHero);
	LcfWidgetBinding::connect<bool>(this, ui->checkTimerA);
	LcfWidgetBinding::connect<bool>(this, ui->checkTimerB);
	LcfWidgetBinding::connect<bool>(this, ui->checkTransparent);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboMoveType);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboMoveFrequency);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboCondition);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboLayer);
	LcfWidgetBinding::connect<bool>(this, ui->checkOverlapForbidden);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboAnimationType);
	LcfWidgetBinding::connect<int32_t>(this, ui->comboMoveSpeed);
}

EventPageWidget::~EventPageWidget()
{
	delete m_tileItem;
	delete m_charaItem;
	delete ui;
}
lcf::rpg::EventPage *EventPageWidget::eventPage() const
{
	return m_eventPage;
}

void EventPageWidget::setEventPage(lcf::rpg::EventPage *eventPage)
{
	auto& database = m_project.database();
	const bool isRPG2k3 = database.system.ldb_id == 2003;

	ui->spinVarValue->setMinimum(isRPG2k3 ? -9999999 : -999999);
	ui->spinVarValue->setMaximum(isRPG2k3 ? 9999999 : 999999);

	m_eventPage = eventPage;
	LcfWidgetBinding::bind(ui->checkSwitchA, eventPage->condition.flags.switch_a);
	LcfWidgetBinding::bind(ui->comboSwitchA, eventPage->condition.switch_a_id);
	LcfWidgetBinding::bind(ui->checkSwitchB, eventPage->condition.flags.switch_b);
	LcfWidgetBinding::bind(ui->comboSwitchB, eventPage->condition.switch_b_id);
	LcfWidgetBinding::bind(ui->checkVar, eventPage->condition.flags.variable);
	LcfWidgetBinding::bind(ui->comboVariable, eventPage->condition.variable_id);
	LcfWidgetBinding::bind(ui->comboVarOperation, eventPage->condition.compare_operator);
	LcfWidgetBinding::bind(ui->spinVarValue, eventPage->condition.variable_value);
	LcfWidgetBinding::bind(ui->checkItem, eventPage->condition.flags.item);
	LcfWidgetBinding::bind(ui->comboItem, eventPage->condition.item_id);
	LcfWidgetBinding::bind(ui->checkHero, eventPage->condition.flags.actor);
	LcfWidgetBinding::bind(ui->comboHero, eventPage->condition.actor_id);
	LcfWidgetBinding::bind(ui->checkTimerA, eventPage->condition.flags.timer);
	LcfWidgetBinding::bind(ui->checkTimerB, eventPage->condition.flags.timer2);
	LcfWidgetBinding::bind(ui->checkTransparent, eventPage->translucent);
	LcfWidgetBinding::bind(ui->comboMoveType, eventPage->move_type);
	LcfWidgetBinding::bind(ui->comboMoveFrequency, eventPage->move_frequency);
	LcfWidgetBinding::bind(ui->comboCondition, eventPage->trigger);
	LcfWidgetBinding::bind(ui->comboLayer, eventPage->layer);
	LcfWidgetBinding::bind(ui->checkOverlapForbidden, eventPage->overlap_forbidden);
	LcfWidgetBinding::bind(ui->comboAnimationType, eventPage->animation_type);
	LcfWidgetBinding::bind(ui->comboMoveSpeed, eventPage->move_speed);

	ui->spinTimerAMin->setValue(eventPage->condition.timer_sec/60);
	ui->spinTimerASec->setValue(eventPage->condition.timer_sec%60);
	ui->spinTimerBMin->setValue(eventPage->condition.timer2_sec/60);
	ui->spinTimerBSec->setValue(eventPage->condition.timer2_sec%60);

	m_effect->setEnabled(m_eventPage->translucent);
	updateGraphic();

	ui->commands->setData(m_project, eventPage);

	ui->comboSwitchA->setEnabled(ui->checkSwitchA->isChecked());
	ui->comboSwitchB->setEnabled(ui->checkSwitchB->isChecked());
	ui->comboVariable->setEnabled(ui->checkVar->isChecked());
	ui->comboVarOperation->setEnabled(isRPG2k3 && ui->checkVar->isChecked());
	ui->spinVarValue->setEnabled(ui->checkVar->isChecked());
	ui->spinTimerAMin->setEnabled(ui->checkTimerA->isChecked());
	ui->spinTimerASec->setEnabled(ui->checkTimerA->isChecked());
	ui->checkTimerB->setEnabled(isRPG2k3);
	ui->spinTimerBMin->setEnabled(ui->checkTimerB->isChecked());
	ui->spinTimerBSec->setEnabled(ui->checkTimerB->isChecked());
	ui->comboItem->setEnabled(ui->checkItem->isChecked());
	ui->comboHero->setEnabled(ui->checkHero->isChecked());
	ui->label->setEnabled(ui->comboMoveType->currentIndex() != lcf::rpg::EventPage::MoveType_stationary);
	ui->comboMoveFrequency->setEnabled(ui->comboMoveType->currentIndex() != lcf::rpg::EventPage::MoveType_stationary);
	ui->pushMovePattern->setEnabled(ui->comboMoveType->currentIndex() == lcf::rpg::EventPage::MoveType_custom);
}

void EventPageWidget::on_comboMoveType_currentIndexChanged(int index)
{
	ui->label->setEnabled(index != lcf::rpg::EventPage::MoveType_stationary);
	ui->comboMoveFrequency->setEnabled(index != lcf::rpg::EventPage::MoveType_stationary);
	ui->pushMovePattern->setEnabled(index == lcf::rpg::EventPage::MoveType_custom);
}

void EventPageWidget::on_checkVar_toggled(bool checked)
{
	auto& database = m_project.database();
	const bool isRPG2k3 = database.system.ldb_id == 2003;
	ui->comboVarOperation->setEnabled(isRPG2k3 && checked);
}

void EventPageWidget::on_checkTransparent_toggled(bool checked)
{
	m_effect->setEnabled(checked);
}

void EventPageWidget::on_spinTimerAMin_valueChanged(int arg1)
{
	if (!m_eventPage)
		return;
	m_eventPage->condition.timer_sec = arg1*60 + ui->spinTimerASec->value();
}

void EventPageWidget::on_spinTimerASec_valueChanged(int arg1)
{
	if (!m_eventPage)
		return;
	m_eventPage->condition.timer_sec = ui->spinTimerAMin->value()*60 + arg1;
}

void EventPageWidget::on_spinTimerBMin_valueChanged(int arg1)
{
	if (!m_eventPage)
		return;
	m_eventPage->condition.timer2_sec = arg1*60 + ui->spinTimerBSec->value();
}

void EventPageWidget::on_spinTimerBSec_valueChanged(int arg1)
{
	if (!m_eventPage)
		return;
	m_eventPage->condition.timer2_sec = ui->spinTimerBMin->value()*60 + arg1;
}

void EventPageWidget::on_pushSetSprite_clicked()
{
	if (!m_eventPage) {
		return;
	}

	const bool tile = m_eventPage->character_name.empty();
	auto* widget = new PickerCharsetWidget(tile ? 0 : m_eventPage->character_index, this);
	widget->setFrameSelection(m_eventPage->character_direction, m_eventPage->character_pattern);
	widget->setTileIndex(tile ? m_eventPage->character_index : 0);
	PickerDialog dialog(m_project, FileFinder::FileType::Image, widget, this);
	dialog.setNoneEntry(tr("(Chipset)"));
	bool selected = false;
	QString name;
	connect(&dialog, &PickerDialog::fileSelected, this, [&](const QString& baseName) {
		selected = true;
		name = baseName;
	});
	dialog.setDirectoryAndFile(CHARSET, ToQString(m_eventPage->character_name));
	if (dialog.exec() != QDialog::Accepted || !selected) {
		return;
	}

	m_eventPage->character_name = ToDBString(name);
	if (name.isEmpty()) {
		// A tile of the chipset: character_index is the tile
		m_eventPage->character_index = widget->tileIndex();
	} else {
		m_eventPage->character_index = widget->index();
		m_eventPage->character_direction = widget->direction();
		m_eventPage->character_pattern = widget->pattern();
	}
	updateGraphic();
}

void EventPageWidget::updateGraphic()
{
	if (m_eventPage->character_name.empty())
	{
		QPixmap pix(16,16);
		pix.fill(QColor(0,0,0,0));
		core().beginPainting(pix);
		core().renderTile(10000 + static_cast<short>(m_eventPage->character_index), QRect(0,0,16,16));
		core().endPainting();
		m_tileItem->setPixmap(pix);
		m_tileItem->setVisible(true);
		m_charaItem->setVisible(false);
		m_scene->setSceneRect(0,0,32,32);
	}
	else
	{
		m_charaItem->refresh(ToQString(m_eventPage->character_name), m_eventPage->character_index);
		m_charaItem->setFrame(m_eventPage->character_pattern);
		m_charaItem->setFacing(m_eventPage->character_direction);
		m_tileItem->setVisible(false);
		m_charaItem->setVisible(true);
		m_scene->setSceneRect(0,0,48,64);
	}
}

void EventPageWidget::on_pushMovePattern_clicked()
{
	if (!m_eventPage) {
		return;
	}
	MoveRouteDialog dialog(m_project, m_eventPage->move_route, this);
	dialog.exec();
}

void EventPageWidget::setContext(const QString& context, const NavLocation& origin) {
	ui->commands->setContext(context, origin);
}

namespace {
	const char* ExpandedKey = "EventsPanel/pageSettingsExpanded";
}

void EventPageWidget::setAdaptive() {
	auto* grid = qobject_cast<QGridLayout*>(layout());
	if (!grid || m_wideMode != -1) {
		return;
	}
	for (int i = 0; i < grid->count(); ++i) {
		QWidget* widget = grid->itemAt(i)->widget();
		if (!widget) {
			continue;
		}
		Cell cell;
		cell.widget = widget;
		grid->getItemPosition(i, &cell.row, &cell.column, &cell.rows, &cell.columns);
		if (widget->isAncestorOf(ui->commands)) {
			m_commandsCell = cell;
		} else {
			m_cells.push_back(cell);
		}
	}
	if (!m_commandsCell.widget) {
		return;
	}
	delete grid;

	m_summary = new QToolButton(this);
	m_summary->setCheckable(true);
	m_summary->setAutoRaise(true);
	m_summary->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	m_summary->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
	// The text is cut to the width (see updateSummary), else a long one widens the panel
	m_summary->setMinimumWidth(40);
	m_summary->setToolTip(tr("Conditions, graphic, trigger and movement of the page"));
	connect(m_summary, &QToolButton::toggled, this, &EventPageWidget::setExpanded);

	m_settings = new QWidget();
	new QGridLayout(m_settings);
	m_settings->layout()->setContentsMargins(0, 0, 0, 0);
	m_scroll = new QScrollArea();
	m_scroll->setWidget(m_settings);
	m_scroll->setWidgetResizable(true);
	m_scroll->setFrameShape(QFrame::NoFrame);
	m_splitter = new QSplitter(Qt::Vertical, this);
	m_splitter->addWidget(m_scroll);

	m_wide = new QWidget();
	auto* wide_grid = new QGridLayout(m_wide);
	wide_grid->setContentsMargins(0, 0, 0, 0);
	// Else the settings column sets the minimum height of the window
	m_wideScroll = new QScrollArea(this);
	m_wideScroll->setWidget(m_wide);
	m_wideScroll->setWidgetResizable(true);
	m_wideScroll->setFrameShape(QFrame::NoFrame);

	auto* box = new QVBoxLayout(this);
	box->setContentsMargins(0, 0, 0, 0);
	box->addWidget(m_summary);
	box->addWidget(m_splitter, 1);
	box->addWidget(m_wideScroll, 1);

	m_expanded = QSettings().value(ExpandedKey, false).toBool();
	// The summary follows the changes, a look now and then is cheap
	auto* timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, [this] {
		if (m_summary->isVisible()) {
			updateSummary();
		}
	});
	timer->start(500);

	m_wideMode = 0;
	// The dialog chooses the layout for all its pages, see setWideLayout()
	arrange(false);
}

void EventPageWidget::setWideLayout(bool wide) {
	if (m_wideMode != -1 && m_wideMode != (wide ? 1 : 0)) {
		arrange(wide);
	}
}

void EventPageWidget::resizeEvent(QResizeEvent* event) {
	QWidget::resizeEvent(event);
	if (m_summary) {
		// Once the layout gave the summary its width
		QTimer::singleShot(0, this, &EventPageWidget::updateSummary);
	}
}

void EventPageWidget::arrange(bool wide) {
	// Moving a widget to another layout takes it out of the old one
	if (wide) {
		auto* grid = static_cast<QGridLayout*>(m_wide->layout());
		for (const auto& cell : m_cells) {
			grid->addWidget(cell.widget, cell.row, cell.column, cell.rows, cell.columns);
		}
		const auto& c = m_commandsCell;
		grid->addWidget(c.widget, c.row, c.column, c.rows, c.columns);
	} else {
		auto* grid = static_cast<QGridLayout*>(m_settings->layout());
		for (const auto& cell : m_cells) {
			grid->addWidget(cell.widget, cell.row, cell.column, cell.rows, cell.columns);
		}
		m_splitter->addWidget(m_commandsCell.widget);
		m_splitter->setStretchFactor(1, 1);
	}
	m_wideMode = wide ? 1 : 0;
	m_wideScroll->setVisible(wide);
	m_summary->setVisible(!wide);
	m_splitter->setVisible(!wide);
	setExpanded(m_expanded);
	updateSummary();
}

void EventPageWidget::setExpanded(bool expanded) {
	if (expanded != m_expanded) {
		m_expanded = expanded;
		QSettings().setValue(ExpandedKey, expanded);
	}
	QSignalBlocker blocker(m_summary);
	m_summary->setChecked(expanded);
	m_summary->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
	m_scroll->setVisible(expanded);
	if (expanded) {
		m_splitter->setSizes({ 300, 400 });
	}
}

void EventPageWidget::updateSummary() {
	if (!m_summary || !m_eventPage) {
		return;
	}
	const QString full = summary(m_project, *m_eventPage);
	// Room for the arrow and the margins
	const QString text = m_summary->fontMetrics().elidedText(full, Qt::ElideRight, std::max(0, m_summary->width() - 40));
	m_summary->setToolTip(full);
	if (m_summary->text() != text) {
		m_summary->setText(text);
		// Autostart and parallel stand out, like in the list of events
		const int trigger = m_eventPage->trigger;
		QString color;
		if (trigger == lcf::rpg::EventPage::Trigger_auto_start) {
			color = "color: rgb(214, 110, 0); font-weight: bold;";
		} else if (trigger == lcf::rpg::EventPage::Trigger_parallel) {
			color = "color: rgb(40, 120, 220); font-weight: bold;";
		}
		m_summary->setStyleSheet(QString("QToolButton { text-align: left; %1 }").arg(color));
	}
}

QString EventPageWidget::summary(const ProjectData& project, const lcf::rpg::EventPage& page) {
	using Page = lcf::rpg::EventPage;
	const auto& db = project.database();
	auto named = [](const auto& list, int id, const char* prefix) {
		QString name;
		if (id > 0 && id <= static_cast<int>(list.size())) {
			name = ToQString(list[id - 1].name);
		}
		return QString("%1[%2%3]").arg(prefix).arg(id, 4, 10, QChar('0')).arg(name.isEmpty() ? QString() : ":" + name);
	};

	QStringList parts;
	switch (page.trigger) {
		case Page::Trigger_action: parts << tr("Action Key"); break;
		case Page::Trigger_touched: parts << tr("Touched"); break;
		case Page::Trigger_collision: parts << tr("Collision"); break;
		case Page::Trigger_auto_start: parts << tr("Autostart"); break;
		case Page::Trigger_parallel: parts << tr("Parallel"); break;
		default: break;
	}

	const auto& c = page.condition;
	if (c.flags.switch_a) {
		parts << named(db.switches, c.switch_a_id, "S") + " ON";
	}
	if (c.flags.switch_b) {
		parts << named(db.switches, c.switch_b_id, "S") + " ON";
	}
	if (c.flags.variable) {
		static const char* ops[] = { "==", ">=", "<=", ">", "<", "!=" };
		const int op = c.compare_operator;
		parts << QString("%1 %2 %3").arg(named(db.variables, c.variable_id, "V"))
			.arg(op >= 0 && op < 6 ? ops[op] : ">=").arg(c.variable_value);
	}
	if (c.flags.item) {
		parts << tr("Has %1").arg(named(db.items, c.item_id, "Item"));
	}
	if (c.flags.actor) {
		parts << tr("%1 in party").arg(named(db.actors, c.actor_id, "Hero"));
	}
	if (c.flags.timer) {
		parts << tr("Timer 1 ≤ %1:%2").arg(c.timer_sec / 60).arg(c.timer_sec % 60, 2, 10, QChar('0'));
	}
	if (c.flags.timer2) {
		parts << tr("Timer 2 ≤ %1:%2").arg(c.timer2_sec / 60).arg(c.timer2_sec % 60, 2, 10, QChar('0'));
	}

	switch (page.layer) {
		case Page::Layers_below: parts << tr("Below Hero"); break;
		case Page::Layers_same: parts << tr("Same as Hero"); break;
		case Page::Layers_above: parts << tr("Above Hero"); break;
		default: break;
	}
	if (page.move_type != Page::MoveType_stationary) {
		parts << tr("Moves");
	}
	return parts.join(" · ");
}

void EventPageWidget::selectCommand(int index) {
	ui->commands->selectIndex(index);
}
