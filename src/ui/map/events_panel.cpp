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

#include "events_panel.h"
#include "map_scene.h"
#include "common/dbstring.h"
#include "model/project_data.h"
#include "ui/event/event_commands_widget.h"
#include "ui/event/event_dialog.h"
#include "ui/event/event_text.h"
#include "ui/main_window.h"
#include <lcf/rpg/map.h>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace {
	constexpr int IdRole = Qt::UserRole;
	constexpr int FlagsRole = Qt::UserRole + 1;
	constexpr int Autostart = 1;
	constexpr int Parallel = 2;

	QString triggerName(int trigger) {
		using Page = lcf::rpg::EventPage;
		switch (trigger) {
			case Page::Trigger_action: return EventsPanel::tr("Action Key");
			case Page::Trigger_touched: return EventsPanel::tr("Touched");
			case Page::Trigger_collision: return EventsPanel::tr("Collision");
			case Page::Trigger_auto_start: return EventsPanel::tr("Autostart");
			case Page::Trigger_parallel: return EventsPanel::tr("Parallel");
			default: return QString::number(trigger);
		}
	}
}

EventsPanel::EventsPanel(ProjectData& project, MapScene& scene, QWidget* parent) :
	QWidget(parent), m_project(project), m_scene(scene) {

	// The list
	m_filter = new QLineEdit(this);
	m_filter->setPlaceholderText(tr("Filter by name or ID"));
	m_filter->setClearButtonEnabled(true);
	m_triggerFilter = new QComboBox(this);
	m_triggerFilter->addItem(tr("All events"), 0);
	m_triggerFilter->addItem(tr("Autostart"), Autostart);
	m_triggerFilter->addItem(tr("Parallel"), Parallel);
	m_triggerFilter->addItem(tr("Autostart or parallel"), Autostart | Parallel);
	m_triggerFilter->setToolTip(tr("Events with a page of this trigger"));

	m_list = new QTreeWidget(this);
	m_list->setHeaderLabels({ tr("ID"), tr("Name"), tr("Position"), tr("Trigger") });
	m_list->setRootIsDecorated(false);
	m_list->setUniformRowHeights(true);
	m_list->setAlternatingRowColors(true);
	m_list->setSortingEnabled(true);
	m_list->sortByColumn(0, Qt::AscendingOrder);
	m_list->header()->setStretchLastSection(true);

	auto* filters = new QHBoxLayout();
	filters->addWidget(m_filter, 1);
	filters->addWidget(m_triggerFilter);

	auto* top = new QWidget(this);
	auto* top_layout = new QVBoxLayout(top);
	top_layout->setContentsMargins(0, 0, 0, 0);
	top_layout->addLayout(filters);
	top_layout->addWidget(m_list, 1);

	// The editor
	m_title = new QLabel(this);
	m_apply = new QPushButton(tr("Apply"), this);
	m_apply->setToolTip(tr("Applies the changes to the map (Ctrl+S saves the map)"));
	m_revert = new QPushButton(tr("Revert"), this);
	m_revert->setToolTip(tr("Drops the changes"));
	auto* title = new QHBoxLayout();
	title->addWidget(m_title, 1);
	title->addWidget(m_apply);
	title->addWidget(m_revert);

	m_empty = new QLabel(tr("Select an event in the list or on the map (event layer)."), this);
	m_empty->setAlignment(Qt::AlignCenter);
	m_empty->setWordWrap(true);

	m_editor = new EventDialog(m_project, this);
	m_editor->setEmbedded();
	m_editor->hide();

	auto* bottom = new QWidget(this);
	auto* bottom_layout = new QVBoxLayout(bottom);
	bottom_layout->setContentsMargins(0, 0, 0, 0);
	bottom_layout->addLayout(title);
	bottom_layout->addWidget(m_empty, 1);
	bottom_layout->addWidget(m_editor, 1);

	auto* splitter = new QSplitter(Qt::Vertical, this);
	splitter->addWidget(top);
	splitter->addWidget(bottom);
	splitter->setStretchFactor(1, 3);
	splitter->setSizes({ 200, 600 });

	auto* layout = new QVBoxLayout(this);
	layout->setContentsMargins(4, 4, 4, 4);
	layout->addWidget(splitter);

	connect(m_filter, &QLineEdit::textChanged, this, &EventsPanel::applyFilter);
	connect(m_triggerFilter, &QComboBox::currentIndexChanged, this, &EventsPanel::applyFilter);
	connect(m_list, &QTreeWidget::currentItemChanged, this, &EventsPanel::onCurrentItemChanged);
	connect(m_apply, &QPushButton::clicked, this, &EventsPanel::apply);
	connect(m_revert, &QPushButton::clicked, this, &EventsPanel::discardChanges);
	connect(&m_scene, &MapScene::eventsChanged, this, &EventsPanel::onEventsChanged);
	connect(&m_scene, &MapScene::eventTileSelected, this, &EventsPanel::onTileSelected);

	// The pages don't tell about changes, a look now and then is cheap
	auto* timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, &EventsPanel::updateState);
	timer->start(400);

	refreshList();
	updateState();
}

void EventsPanel::refreshList() {
	m_updating = true;
	m_list->setSortingEnabled(false);
	m_list->clear();
	QTreeWidgetItem* current = nullptr;
	for (const auto& event : m_scene.map().events) {
		int flags = 0;
		QStringList triggers;
		QStringList pages;
		for (size_t i = 0; i < event.pages.size(); ++i) {
			const int trigger = event.pages[i].trigger;
			if (trigger == lcf::rpg::EventPage::Trigger_auto_start) {
				flags |= Autostart;
			} else if (trigger == lcf::rpg::EventPage::Trigger_parallel) {
				flags |= Parallel;
			}
			if (!triggers.contains(triggerName(trigger))) {
				triggers << triggerName(trigger);
			}
			pages << tr("Page %1: %2").arg(i + 1).arg(triggerName(trigger));
		}

		auto* item = new QTreeWidgetItem(m_list);
		item->setText(0, QString("%1").arg(event.ID, 4, 10, QChar('0')));
		item->setText(1, ToQString(event.name));
		item->setText(2, QString("(%1, %2)").arg(event.x).arg(event.y));
		item->setText(3, triggers.join(", "));
		item->setToolTip(3, pages.join("\n"));
		item->setData(0, IdRole, event.ID);
		item->setData(0, FlagsRole, flags);
		if (flags) {
			// Autostart and parallel events run by themselves, easy to spot
			QFont font = item->font(3);
			font.setBold(true);
			item->setFont(3, font);
			item->setForeground(3, (flags & Autostart) ? QColor(214, 110, 0) : QColor(40, 120, 220));
		}
		if (event.ID == m_eventId) {
			current = item;
		}
	}
	m_list->setSortingEnabled(true);
	for (int i = 0; i < m_list->columnCount() - 1; ++i) {
		m_list->resizeColumnToContents(i);
	}
	if (current) {
		m_list->setCurrentItem(current);
	}
	m_updating = false;
	applyFilter();
}

void EventsPanel::applyFilter() {
	const QString text = m_filter->text().trimmed();
	const int flags = m_triggerFilter->currentData().toInt();
	for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
		auto* item = m_list->topLevelItem(i);
		bool visible = !flags || (item->data(0, FlagsRole).toInt() & flags);
		if (visible && !text.isEmpty()) {
			bool number = false;
			const int id = text.toInt(&number);
			visible = (number && item->data(0, IdRole).toInt() == id)
				|| item->text(0).contains(text) || item->text(1).contains(text, Qt::CaseInsensitive);
		}
		item->setHidden(!visible);
	}
}

void EventsPanel::selectInList(int id) {
	m_updating = true;
	QTreeWidgetItem* found = nullptr;
	for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
		if (m_list->topLevelItem(i)->data(0, IdRole).toInt() == id) {
			found = m_list->topLevelItem(i);
			break;
		}
	}
	if (found) {
		m_list->setCurrentItem(found);
		m_list->scrollToItem(found);
	} else {
		m_list->setCurrentItem(nullptr);
	}
	m_updating = false;
}

void EventsPanel::onCurrentItemChanged(QTreeWidgetItem* current) {
	if (m_updating || !current) {
		return;
	}
	const int id = current->data(0, IdRole).toInt();
	if (id == m_eventId) {
		return;
	}
	if (!showEvent(id)) {
		// Cancelled: the list shows the event being edited
		QTimer::singleShot(0, this, [this] { selectInList(m_eventId); });
		return;
	}
	// The event on the map too
	auto* main_window = MainWindow::instance();
	const auto& events = m_scene.map().events;
	auto ev = std::find_if(events.begin(), events.end(), [id](const auto& e) { return e.ID == id; });
	if (main_window && main_window->currentScene() == &m_scene && ev != events.end()) {
		main_window->selectTile(ev->x, ev->y);
		m_scene.centerOnTile(ev->x, ev->y);
	}
}

void EventsPanel::onTileSelected(int x, int y) {
	const auto& events = m_scene.map().events;
	auto ev = std::find_if(events.begin(), events.end(), [x, y](const auto& e) { return e.x == x && e.y == y; });
	if (ev == events.end() || ev->ID == m_eventId) {
		return;
	}
	// Not while the scene handles the click: showEvent can ask about changes
	// (and the event may be shown by then, e.g. by the history, on a command)
	QTimer::singleShot(0, this, [this, id = ev->ID] {
		if (id != m_eventId) {
			showEvent(id);
		}
	});
}

bool EventsPanel::showEvent(int id, int page, int line) {
	if (id == m_eventId && hasPendingChanges()) {
		// Keeps the changes
		m_editor->selectPage(page, line);
		return true;
	}
	if (id != m_eventId && !confirmPendingChanges()) {
		return false;
	}
	const auto& events = m_scene.map().events;
	auto ev = std::find_if(events.begin(), events.end(), [id](const auto& e) { return e.ID == id; });
	if (ev == events.end()) {
		return false;
	}

	lcf::rpg::Event event = *ev;
	m_editor->setLocation(EventText::mapEventLocation(m_project, m_scene.id(), event), m_scene.id());
	m_editor->setEvent(event);
	m_editor->selectPage(page, line);
	m_eventId = id;
	m_empty->hide();
	m_editor->show();
	selectInList(id);
	updateState();
	return true;
}

bool EventsPanel::hasPendingChanges() const {
	return m_eventId != 0 && m_editor->isModified();
}

bool EventsPanel::confirmPendingChanges() {
	if (!hasPendingChanges()) {
		return true;
	}
	QMessageBox box(QMessageBox::Question, tr("Event changes"),
		tr("Event %1 \"%2\" on %3 has changes. Apply them?")
			.arg(m_eventId, 4, 10, QChar('0'))
			.arg(ToQString(m_editor->currentEvent().name))
			.arg(m_scene.mapName()),
		QMessageBox::Apply | QMessageBox::Discard | QMessageBox::Cancel, this);
	box.setDefaultButton(QMessageBox::Apply);
	switch (box.exec()) {
		case QMessageBox::Apply:
			apply();
			return true;
		case QMessageBox::Discard:
			discardChanges();
			return true;
		default:
			return false;
	}
}

void EventsPanel::apply() {
	if (!hasPendingChanges()) {
		return;
	}
	m_applying = true;
	const bool applied = m_scene.applyEvent(m_editor->currentEvent());
	m_applying = false;
	if (applied) {
		m_editor->markApplied();
	}
	updateState();
}

void EventsPanel::discardChanges() {
	if (m_eventId == 0) {
		return;
	}
	reload();
}

void EventsPanel::focusList() {
	m_list->setFocus(Qt::ShortcutFocusReason);
	if (!m_list->currentItem() && m_list->topLevelItemCount() > 0) {
		selectInList(m_list->topLevelItem(0)->data(0, IdRole).toInt());
	}
}

NavLocation EventsPanel::location() const {
	for (auto* commands : m_editor->findChildren<EventCommandsWidget*>()) {
		if (commands->isVisible() && commands->location().isValid()) {
			return commands->location();
		}
	}
	if (m_eventId == 0) {
		return {};
	}
	return { NavLocation::Kind::MapEvent, m_scene.id(), 0, 0, m_eventId, 1, 0 };
}

void EventsPanel::reload() {
	const int id = m_eventId;
	const NavLocation where = location();
	const auto& events = m_scene.map().events;
	if (std::none_of(events.begin(), events.end(), [id](const auto& e) { return e.ID == id; })) {
		clearEditor();
		return;
	}
	// Not asked again: the changes are gone
	m_eventId = 0;
	showEvent(id, where.page, where.line);
}

void EventsPanel::onEventsChanged() {
	refreshList();
	if (m_applying || m_eventId == 0) {
		return;
	}
	// Changed elsewhere, e.g. in the event dialog or by undo. Changes here win.
	if (!hasPendingChanges()) {
		reload();
	}
}

void EventsPanel::clearEditor() {
	m_eventId = 0;
	m_editor->hide();
	m_empty->show();
	selectInList(0);
	updateState();
}

void EventsPanel::updateState() {
	if (m_eventId == 0) {
		m_title->setText(tr("No event selected"));
		m_apply->setEnabled(false);
		m_revert->setEnabled(false);
		return;
	}
	const bool modified = m_editor->isModified();
	const auto event = m_editor->currentEvent();
	m_title->setText(QString("<b>%1</b>: %2 (%3, %4)%5")
		.arg(event.ID, 4, 10, QChar('0'))
		.arg(ToQString(event.name).toHtmlEscaped())
		.arg(event.x).arg(event.y)
		.arg(modified ? " *" : ""));
	// Enabled even before the next look finds the changes, unchanged they do nothing
	m_apply->setEnabled(true);
	m_revert->setEnabled(true);
}
