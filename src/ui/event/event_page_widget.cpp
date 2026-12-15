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
#include <algorithm>
#include <tuple>
#include <QMessageBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QButtonGroup>
#include <QRadioButton>
#include <QBoxLayout>
#include <QAbstractSpinBox>
#include <QWheelEvent>
#include "ui/common/rpg_combobox.h"
#include <QComboBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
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

	// The binding sets the lists without signals
	for (const auto& sync : m_optionSyncs) {
		sync();
	}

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
	const char* CommandsHeightKey = "EventsPanel/commandsHeight";
	/** Wider than the vertical scroll bar, else showing it switches back */
	constexpr int ReflowMargin = 24;
	/** Above the commands, two columns only with room to spare, else they are cramped */
	constexpr int TwoColumnsSpare = 120;
	/** One column: a box is a title over a line, no frame or background */
	const char* SectionStyle =
		"QGroupBox { border: none; border-top: 1px solid %1; background: transparent;"
		" margin: 0px; margin-top: 1.4em; padding: 0px; font-weight: bold; }"
		"QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 0px; padding: 0px; }"
		"QGroupBox > * { font-weight: normal; }";
}

PageSettingsWidget::PageSettingsWidget(std::vector<Cell> cells) : m_cells(std::move(cells)) {
	std::stable_sort(m_cells.begin(), m_cells.end(), [](const Cell& a, const Cell& b) {
		return std::tie(a.row, a.column) < std::tie(b.row, b.column);
	});
	for (const auto& cell : m_cells) {
		cell.widget->setParent(this);
		if (auto* box = qobject_cast<QGroupBox*>(cell.widget); box && box->layout()) {
			m_margins[box] = box->layout()->contentsMargins();
		}
	}
	// Else the longest name sets the width, wider than the events panel
	for (auto* combo : findChildren<QComboBox*>()) {
		combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		combo->setMinimumContentsLength(8);
	}
	for (auto* combo : findChildren<RpgComboBoxBase*>()) {
		if (combo->layout()) {
			combo->layout()->setContentsMargins(0, 0, 0, 0);
		}
	}
	// The wheel scrolls the settings, it changes a value only once clicked
	for (auto* widget : findChildren<QWidget*>()) {
		if (qobject_cast<QComboBox*>(widget) || qobject_cast<QAbstractSpinBox*>(widget)) {
			widget->setFocusPolicy(Qt::StrongFocus);
			widget->installEventFilter(this);
		}
	}
	for (auto* button : findChildren<QPushButton*>()) {
		if (button->text() == "...") {
			button->setMaximumWidth(button->fontMetrics().horizontalAdvance("...") + 24);
		}
	}
	arrange(true);
}

int PageSettingsWidget::oneColumnWidth() const {
	int width = 0;
	for (const auto& cell : m_cells) {
		const QWidget* w = cell.widget;
		width = std::max(width, std::max(w->minimumSizeHint().width(), w->minimumWidth()));
	}
	return width;
}

int PageSettingsWidget::twoColumnsWidth() const {
	return m_twoColumns ? layout()->minimumSize().width() : m_twoColumnsWidth;
}

bool PageSettingsWidget::eventFilter(QObject* watched, QEvent* event) {
	if (event->type() == QEvent::Wheel && !static_cast<QWidget*>(watched)->hasFocus()) {
		// To the viewport of the scroll area, if any
		if (parentWidget()) {
			QCoreApplication::sendEvent(parentWidget(), event);
		}
		return true;
	}
	return QWidget::eventFilter(watched, event);
}

void PageSettingsWidget::setSpare(int spare) {
	if (spare != m_spare) {
		m_spare = spare;
		m_settled = false;
		reflow();
	}
}

void PageSettingsWidget::addAlternative(QWidget* two_columns, QWidget* one_column) {
	m_alternatives.push_back({ two_columns, one_column });
	two_columns->setVisible(m_twoColumns);
	one_column->setVisible(!m_twoColumns);
}

QSize PageSettingsWidget::minimumSizeHint() const {
	// Narrower than two columns it goes to one
	QSize size = QWidget::minimumSizeHint();
	size.setWidth(oneColumnWidth());
	return size;
}

void PageSettingsWidget::resizeEvent(QResizeEvent* event) {
	QWidget::resizeEvent(event);
	reflow();
}

void PageSettingsWidget::showEvent(QShowEvent* event) {
	QWidget::showEvent(event);
	// Hidden, it may have had any size: decide afresh for the one it has now
	m_settled = false;
	reflow();
}

void PageSettingsWidget::reflow() {
	if (!isVisible()) {
		return;
	}
	if (m_twoColumns) {
		m_twoColumnsWidth = layout()->minimumSize().width();
	}
	// Apart to not flicker, except the first time: the same width, the same columns
	const int margin = m_settled ? ReflowMargin : 0;
	m_settled = true;
	if (m_twoColumns && width() < m_twoColumnsWidth + m_spare) {
		arrange(false);
	} else if (!m_twoColumns && width() >= m_twoColumnsWidth + m_spare + margin) {
		arrange(true);
	}
}

void PageSettingsWidget::arrange(bool two_columns) {
	m_twoColumns = two_columns;
	// The widgets stay, children of this
	delete layout();
	auto* grid = new QGridLayout(this);
	grid->setContentsMargins(0, 0, 0, 0);
	for (int i = 0; i < static_cast<int>(m_cells.size()); ++i) {
		const auto& cell = m_cells[i];
		if (two_columns) {
			grid->addWidget(cell.widget, cell.row, cell.column, cell.rows, cell.columns);
		} else {
			grid->addWidget(cell.widget, i, 0);
		}
	}
	// One column, the boxes are just titled sections
	for (auto it = m_margins.begin(); it != m_margins.end(); ++it) {
		// The color of the frames around (Fusion draws them with it)
		const QString line = palette().window().color().darker(140).name();
		it.key()->setStyleSheet(two_columns ? QString() : QString(SectionStyle).arg(line));
		it.key()->layout()->setContentsMargins(two_columns ? it.value() : QMargins(0, 4, 0, 8));
	}
	for (const auto& [two, one] : m_alternatives) {
		two->setVisible(two_columns);
		one->setVisible(!two_columns);
	}
	// Extra height below, not inside the boxes
	grid->setRowStretch(grid->rowCount(), 1);
	if (two_columns) {
		m_twoColumnsWidth = grid->minimumSize().width();
	}
}

void EventPageWidget::setAdaptive() {
	auto* grid = qobject_cast<QGridLayout*>(layout());
	if (!grid || m_wideMode != -1) {
		return;
	}
	std::vector<PageSettingsWidget::Cell> cells;
	QWidget* commands = nullptr;
	for (int i = 0; i < grid->count(); ++i) {
		QWidget* widget = grid->itemAt(i)->widget();
		if (!widget) {
			continue;
		}
		if (widget->isAncestorOf(ui->commands)) {
			commands = widget;
			continue;
		}
		PageSettingsWidget::Cell cell;
		cell.widget = widget;
		grid->getItemPosition(i, &cell.row, &cell.column, &cell.rows, &cell.columns);
		cells.push_back(cell);
	}
	if (!commands) {
		return;
	}
	delete grid;

	m_summary = new QPushButton(this);
	m_summary->setCheckable(true);
	m_summary->setFlat(true);
	m_summary->setCursor(Qt::PointingHandCursor);
	m_summary->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
	// The text is cut to the width (see updateSummary), else a long one widens the panel
	m_summary->setMinimumWidth(40);
	m_summary->setToolTip(tr("Conditions, graphic, trigger and movement of the page"));
	connect(m_summary, &QPushButton::toggled, this, &EventPageWidget::setExpanded);

	m_settings = new PageSettingsWidget(std::move(cells));
	// One column has room for a line of choices, quicker than a list
	const QString theme = palette().window().color().lightness() >= 128 ? ":/bright/" : ":/dark/";
	addOptions(ui->comboLayer, {
		{ tr("Below"), QIcon(theme + "layer-low") },
		{ tr("Same"), QIcon(theme + "layer-high") },
		{ tr("Above"), QIcon(theme + "layer-event") } });
	addOptions(ui->comboMoveSpeed, {
		{ "1/8", {} }, { "1/4", {} }, { "1/2", {} }, { "1", {} }, { "2", {} }, { "4", {} } });
	m_scroll = new QScrollArea();
	m_scroll->setWidget(m_settings);
	m_scroll->setWidgetResizable(true);
	m_scroll->setFrameShape(QFrame::NoFrame);
	m_splitter = new QSplitter(Qt::Vertical, this);
	m_splitter->addWidget(m_scroll);
	m_splitter->addWidget(commands);
	m_splitter->setCollapsible(0, false);
	m_splitter->setCollapsible(1, false);
	connect(m_splitter, &QSplitter::splitterMoved, this, [this] {
		if (m_wideMode == 0 && m_expanded) {
			QSettings().setValue(CommandsHeightKey, m_splitter->sizes().value(1));
		}
	});

	auto* box = new QVBoxLayout(this);
	box->setContentsMargins(0, 0, 0, 0);
	box->addWidget(m_summary);
	box->addWidget(m_splitter, 1);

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

void EventPageWidget::addOptions(QComboBox* combo, const std::vector<std::pair<QString, QIcon>>& options) {
	auto* row = new QWidget(combo->parentWidget());
	auto* box = new QHBoxLayout(row);
	box->setContentsMargins(0, 0, 0, 0);
	auto* group = new QButtonGroup(row);
	for (int i = 0; i < static_cast<int>(options.size()); ++i) {
		auto* button = new QRadioButton(options[i].first, row);
		button->setIcon(options[i].second);
		button->setToolTip(combo->itemText(i));
		group->addButton(button, i);
		box->addWidget(button);
	}
	box->addStretch(1);
	// Right below the list it stands for
	auto* layout = qobject_cast<QBoxLayout*>(combo->parentWidget()->layout());
	if (layout) {
		layout->insertWidget(layout->indexOf(combo) + 1, row);
	}
	auto sync = [combo, group] {
		if (auto* button = group->button(combo->currentIndex())) {
			QSignalBlocker blocker(group);
			button->setChecked(true);
		}
	};
	connect(group, &QButtonGroup::idToggled, combo, [combo](int id, bool checked) {
		// The list keeps the value, see setEventPage()
		if (checked && combo->currentIndex() != id) {
			combo->setCurrentIndex(id);
		}
	});
	connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), group, sync);
	m_optionSyncs.push_back(sync);
	sync();
	m_settings->addAlternative(combo, row);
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

void EventPageWidget::showEvent(QShowEvent* event) {
	QWidget::showEvent(event);
	if (m_wideMode == 0) {
		// Another page may have moved the splitter
		QTimer::singleShot(0, this, &EventPageWidget::restoreSizes);
	}
}

void EventPageWidget::arrange(bool wide) {
	m_wideMode = wide ? 1 : 0;
	m_splitter->setOrientation(wide ? Qt::Horizontal : Qt::Vertical);
	// Wide, the commands take the extra room, else the settings (when unfolded)
	m_splitter->setStretchFactor(0, wide ? 0 : 1);
	m_splitter->setStretchFactor(1, wide ? 1 : 0);
	const int scroll_bar = m_scroll->verticalScrollBar()->sizeHint().width();
	// No sideways scrolling, the panel is at least one column wide (while unfolded)
	m_scroll->setMinimumWidth(m_settings->oneColumnWidth() + scroll_bar);
	// Beside the commands, two columns as soon as they fit
	m_settings->setSpare(wide ? 0 : TwoColumnsSpare);
	// Narrow, the settings give way (one column) before the commands
	m_splitter->widget(1)->setMinimumWidth(wide ? fontMetrics().averageCharWidth() * 40 : 0);
	m_summary->setVisible(!wide);
	setExpanded(m_expanded);
	updateSummary();
	QTimer::singleShot(0, this, &EventPageWidget::restoreSizes);
}

int EventPageWidget::settingsHeightMissing() const {
	if (!m_scroll || !m_scroll->isVisible()) {
		return 0;
	}
	return m_settings->minimumSizeHint().height() - m_scroll->viewport()->height();
}

void EventPageWidget::restoreSizes() {
	if (!m_splitter || !m_scroll->isVisible()) {
		return;
	}
	if (m_wideMode == 1) {
		const int total = m_splitter->width() - m_splitter->handleWidth();
		const int scroll_bar = m_scroll->verticalScrollBar()->sizeHint().width();
		// Two columns if the commands keep some room
		const int settings = std::max(m_scroll->minimumWidth(),
			std::min(m_settings->twoColumnsWidth() + scroll_bar + ReflowMargin, total - 300));
		if (total > 0) {
			m_splitter->setSizes({ settings, total - settings });
		}
		return;
	}
	const int total = m_splitter->height() - m_splitter->handleWidth();
	if (total <= 0) {
		return;
	}
	// About five lines of commands, the settings are what one looks at now
	const int fallback = fontMetrics().lineSpacing() * 5 + 60;
	const int commands = std::clamp(QSettings().value(CommandsHeightKey, fallback).toInt(), 60, std::max(60, total - 60));
	m_splitter->setSizes({ total - commands, commands });
}

void EventPageWidget::setExpanded(bool expanded) {
	if (expanded != m_expanded) {
		m_expanded = expanded;
		QSettings().setValue(ExpandedKey, expanded);
	}
	QSignalBlocker blocker(m_summary);
	m_summary->setChecked(expanded);
	updateSummary();
	m_scroll->setVisible(expanded || m_wideMode == 1);
	if (expanded && m_wideMode == 0) {
		QTimer::singleShot(0, this, &EventPageWidget::restoreSizes);
	}
}

void EventPageWidget::updateSummary() {
	if (!m_summary || !m_eventPage) {
		return;
	}
	const QString full = summary(m_project, *m_eventPage);
	// A triangle, like a folder in a tree
	const QString arrow = m_expanded ? QString::fromUtf8("\u25BE  ") : QString::fromUtf8("\u25B8  ");
	const auto& metrics = m_summary->fontMetrics();
	const QString text = arrow + metrics.elidedText(full, Qt::ElideRight,
		std::max(0, m_summary->width() - metrics.horizontalAdvance(arrow) - 16));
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
		// A line of text, no button around
		m_summary->setStyleSheet(QString(
			"QPushButton { border: none; background: transparent; text-align: left; padding: 4px 2px; %1 }"
			"QPushButton:hover { color: palette(highlight); }").arg(color));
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
