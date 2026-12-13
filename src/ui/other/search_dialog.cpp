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

#include "search_dialog.h"
#include "ui/main_window.h"
#include "ui/map/map_scene.h"
#include "ui/event/event_dialog.h"
#include "ui/event/event_commands_widget.h"
#include "model/project.h"
#include "model/project_data.h"
#include "common/dbstring.h"
#include "core.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QCompleter>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QThread>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <map>

using EventReferences::Access;
using EventReferences::Kind;

namespace {
	constexpr int ResultRole = Qt::UserRole;

	QString entryText(int id, const QString& name) {
		return QString("%1: %2").arg(QString::number(id).rightJustified(4, '0'), name);
	}
}

SearchDialog::SearchDialog(ProjectData& project, MainWindow& main_window, QWidget *parent, bool embedded) :
	QDialog(parent), m_project(project), m_mainWindow(main_window), m_embedded(embedded)
{
	setWindowTitle(tr("Search"));
	if (m_embedded) {
		setWindowFlags(Qt::Widget);
	} else {
		resize(900, 560);
	}

	m_type = new QComboBox(this);
	m_type->addItem(tr("Switch"), TypeSwitch);
	m_type->addItem(tr("Variable"), TypeVariable);
	m_type->addItem(tr("Item"), TypeItem);
	m_type->addItem(tr("Common event (calls)"), TypeCommonEvent);
	m_type->addItem(tr("Map (teleports)"), TypeMap);
	m_type->addItem(tr("Event name"), TypeEventName);
	m_type->addItem(tr("Text in commands"), TypeText);

	m_target = new QComboBox(this);
	m_target->setEditable(true);
	m_target->setInsertPolicy(QComboBox::NoInsert);
	m_target->setMinimumContentsLength(30);
	m_target->completer()->setFilterMode(Qt::MatchContains);
	m_target->completer()->setCompletionMode(QCompleter::PopupCompletion);
	m_target->completer()->setCaseSensitivity(Qt::CaseInsensitive);

	m_text = new QLineEdit(this);
	m_text->setPlaceholderText(tr("Text, e.g. a word of a message"));
	m_text->setClearButtonEnabled(true);

	m_access = new QComboBox(this);
	m_access->addItem(tr("Any"), -1);
	m_access->addItem(tr("Read (conditions, operands)"), static_cast<int>(Access::Read));
	m_access->addItem(tr("Write (changes it)"), static_cast<int>(Access::Write));

	m_scope = new QComboBox(this);
	m_scope->addItem(tr("Whole project"), ScopeProject);
	m_scope->addItem(tr("Current map"), ScopeCurrentMap);
	m_scope->addItem(tr("Common events"), ScopeCommonEvents);
	m_scope->addItem(tr("Troops"), ScopeTroops);

	m_searchButton = new QPushButton(tr("&Search"), this);
	m_searchButton->setDefault(true);

	m_accessLabel = new QLabel(tr("Use:"), this);
	auto* top = new QHBoxLayout;
	if (m_embedded) {
		// One row, the panel is short
		// Narrow enough for the side panels, the combo popups show the whole text
		for (auto [combo, length] : { std::pair{ m_type, 12 }, { m_target, 14 }, { m_access, 8 }, { m_scope, 10 } }) {
			combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
			combo->setMinimumContentsLength(length);
		}
		m_text->setMinimumWidth(120);
		top->addWidget(new QLabel(tr("Search for:"), this));
		top->addWidget(m_type);
		top->addWidget(m_target, 2);
		top->addWidget(m_text, 2);
		top->addWidget(m_accessLabel);
		top->addWidget(m_access);
		top->addWidget(new QLabel(tr("In:"), this));
		top->addWidget(m_scope);
		top->addWidget(m_searchButton);
	} else {
		auto* targetLayout = new QHBoxLayout;
		targetLayout->addWidget(m_target, 1);
		targetLayout->addWidget(m_text, 1);

		auto* form = new QFormLayout;
		form->addRow(tr("Search for:"), m_type);
		form->addRow(tr("Find:"), targetLayout);
		form->addRow(m_accessLabel, m_access);
		form->addRow(tr("Scope:"), m_scope);

		top->addLayout(form, 1);
		top->addWidget(m_searchButton, 0, Qt::AlignBottom);
	}

	m_results = new QTreeWidget(this);
	m_results->setRootIsDecorated(false);
	m_results->setUniformRowHeights(true);
	m_results->setAlternatingRowColors(true);
	m_results->setSelectionMode(QAbstractItemView::ExtendedSelection);
	m_results->setContextMenuPolicy(Qt::CustomContextMenu);
	m_results->setHeaderLabels({tr("Where"), tr("Line"), tr("Use"), tr("Command")});
	m_results->header()->setStretchLastSection(true);

	m_status = new QLabel(this);
	m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);

	auto* layout = new QVBoxLayout(this);
	if (m_embedded) {
		layout->setContentsMargins(4, 2, 4, 2);
	}
	layout->addLayout(top);
	layout->addWidget(m_results, 1);
	layout->addWidget(m_status);

	connect(m_type, &QComboBox::currentIndexChanged, this, [this] {
		refreshTargets();
		updateInputs();
	});
	connect(m_searchButton, &QPushButton::clicked, this, [this] {
		if (m_searching) {
			*m_stop = true;
		} else {
			search();
		}
	});
	connect(m_results, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) { openResult(item); });
	connect(m_results, &QTreeWidget::customContextMenuRequested, this, &SearchDialog::showContextMenu);

	updateInputs();
}

void SearchDialog::focusInput() {
	QWidget* input = m_text->isVisible() ? static_cast<QWidget*>(m_text) : static_cast<QWidget*>(m_target);
	input->setFocus(Qt::ShortcutFocusReason);
	if (input == m_text) {
		m_text->selectAll();
	} else if (m_target->lineEdit()) {
		m_target->lineEdit()->selectAll();
	}
}

SearchDialog::~SearchDialog() {
	cancelSearch();
}

void SearchDialog::hideEvent(QHideEvent* event) {
	// The panel is hidden e.g. behind another tab of its dock, it goes on
	if (!m_embedded) {
		cancelSearch();
	}
	QDialog::hideEvent(event);
}

void SearchDialog::showEvent(QShowEvent* event) {
	// The names may have changed in the database
	refreshTargets();
	QDialog::showEvent(event);
}

void SearchDialog::keyPressEvent(QKeyEvent* event) {
	if (event->matches(QKeySequence::Copy) && m_results->hasFocus()) {
		copyReferences(false);
		return;
	}
	if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
		// Enter opens a result or searches, it never closes the dialog
		if (m_results->hasFocus()) {
			openResult(m_results->currentItem());
		} else if (!m_searching) {
			search();
		}
		return;
	}
	if (m_embedded && event->key() == Qt::Key_Escape) {
		// Back to the map, the panel stays
		m_mainWindow.focusMap();
		return;
	}
	QDialog::keyPressEvent(event);
}

void SearchDialog::refreshTargets() {
	const int type = m_type->currentData().toInt();
	const int previous = targetId();

	m_target->clear();
	const auto& db = m_project.database();
	auto fill = [this](const auto& list) {
		for (const auto& entry : list) {
			m_target->addItem(entryText(entry.ID, ToQString(entry.name)), entry.ID);
		}
	};

	switch (type) {
		case TypeSwitch:
			fill(db.switches);
			break;
		case TypeVariable:
			fill(db.variables);
			break;
		case TypeItem:
			fill(db.items);
			break;
		case TypeCommonEvent:
			fill(db.commonevents);
			break;
		case TypeMap: {
			std::vector<std::pair<int, QString>> maps;
			for (const auto& info : m_project.treeMap().maps) {
				if (info.ID > 0 && info.type == lcf::rpg::TreeMap::MapType_map) {
					maps.emplace_back(info.ID, ToQString(info.name));
				}
			}
			std::sort(maps.begin(), maps.end());
			for (const auto& [id, name] : maps) {
				m_target->addItem(entryText(id, name), id);
			}
			break;
		}
		default:
			break;
	}

	const int index = m_target->findData(previous);
	m_target->setCurrentIndex(index >= 0 ? index : 0);
}

void SearchDialog::updateInputs() {
	const int type = m_type->currentData().toInt();
	const bool by_text = type == TypeEventName || type == TypeText;
	m_target->setVisible(!by_text);
	m_text->setVisible(by_text);

	const bool has_access = type == TypeSwitch || type == TypeVariable || type == TypeItem;
	m_accessLabel->setVisible(has_access);
	m_access->setVisible(has_access);
}

int SearchDialog::targetId() const {
	const QString text = m_target->currentText().trimmed();
	const int index = m_target->findText(text);
	if (index >= 0) {
		return m_target->itemData(index).toInt();
	}
	// A typed id, e.g. "33" or "0033: Name"
	const auto match = QRegularExpression("^(\\d+)").match(text);
	if (match.hasMatch()) {
		return match.captured(1).toInt();
	}
	// A typed name, or part of it
	if (!text.isEmpty()) {
		const int found = m_target->findText(text, Qt::MatchContains);
		if (found >= 0) {
			return m_target->itemData(found).toInt();
		}
	}
	return 0;
}

void SearchDialog::findUsages(Kind kind, int id) {
	static const std::map<Kind, Type> types = {
		{Kind::Switch, TypeSwitch},
		{Kind::Variable, TypeVariable},
		{Kind::Item, TypeItem},
		{Kind::CommonEvent, TypeCommonEvent},
		{Kind::Map, TypeMap},
	};
	m_type->setCurrentIndex(m_type->findData(types.at(kind)));
	refreshTargets();
	const int index = m_target->findData(id);
	if (index >= 0) {
		m_target->setCurrentIndex(index);
	} else {
		m_target->setEditText(QString::number(id));
	}
	m_access->setCurrentIndex(0);
	m_scope->setCurrentIndex(m_scope->findData(ScopeProject));
	cancelSearch();

	if (m_embedded) {
		m_mainWindow.showSearchPanel();
	} else {
		show();
		raise();
		activateWindow();
	}
	search();
}

void SearchDialog::search() {
	if (m_searching) {
		return;
	}

	const int type = m_type->currentData().toInt();
	ProjectSearch::Query query;
	switch (type) {
		case TypeEventName:
		case TypeText:
			query.type = type == TypeText ? ProjectSearch::Query::Type::Text : ProjectSearch::Query::Type::EventName;
			query.text = m_text->text().trimmed();
			if (query.text.isEmpty()) {
				m_status->setText(tr("Type the text to search for."));
				return;
			}
			break;
		default:
			query.type = ProjectSearch::Query::Type::Reference;
			query.kind = type == TypeSwitch ? Kind::Switch
				: type == TypeVariable ? Kind::Variable
				: type == TypeItem ? Kind::Item
				: type == TypeCommonEvent ? Kind::CommonEvent
				: Kind::Map;
			query.id = targetId();
			if (query.id <= 0) {
				m_status->setText(tr("Choose what to search for."));
				return;
			}
			// Show what a typed name or id was taken for
			if (const int index = m_target->findData(query.id); index >= 0) {
				m_target->setCurrentIndex(index);
			}
			if (m_access->isVisible() && m_access->currentData().toInt() >= 0) {
				query.access = static_cast<Access>(m_access->currentData().toInt());
			}
			break;
	}

	ProjectSearch::Scope scope;
	switch (m_scope->currentData().toInt()) {
		case ScopeCurrentMap: {
			auto* scene = m_mainWindow.currentScene();
			if (!scene) {
				m_status->setText(tr("There is no open map."));
				return;
			}
			scope.map_id = scene->id();
			scope.common_events = false;
			scope.troops = false;
			scope.database = false;
			break;
		}
		case ScopeCommonEvents:
			scope.maps = false;
			scope.troops = false;
			scope.database = false;
			break;
		case ScopeTroops:
			scope.maps = false;
			scope.common_events = false;
			scope.database = false;
			break;
		default:
			break;
	}

	m_results->clear();
	m_results->setColumnHidden(2, query.type != ProjectSearch::Query::Type::Reference);
	m_found.clear();
	m_query = query;
	m_searchScope = scope;
	m_searcher = std::make_unique<ProjectSearch::Searcher>(m_project, m_query);
	m_searching = true;
	m_searchButton->setText(tr("&Stop"));
	if (m_loader) {
		// Already done, it posted the end of the previous search
		m_loader->wait();
		m_loader.reset();
	}
	m_stop = std::make_shared<std::atomic_bool>(false);

	const std::vector<int> ids = ProjectSearch::mapIds(m_project, scope);
	m_mapsDone = 0;
	m_mapsTotal = static_cast<int>(ids.size());
	if (ids.empty()) {
		mapsDone(m_generation);
		return;
	}
	m_status->setText(tr("Searching..."));

	// Open maps are searched with their unsaved changes, they aren't loaded
	std::vector<int> open_ids;
	for (int id : ids) {
		if (m_mainWindow.openedScene(id)) {
			open_ids.push_back(id);
		}
	}

	m_loader.reset(QThread::create([this, ids, open_ids, stop = m_stop, generation = m_generation,
			project = core().project()] {
		for (int id : ids) {
			if (*stop) {
				break;
			}
			std::shared_ptr<const lcf::rpg::Map> map;
			if (std::find(open_ids.begin(), open_ids.end(), id) == open_ids.end()) {
				map = project->loadMap(id);
			}
			// Delivered in the UI thread, dropped if the dialog is gone
			QMetaObject::invokeMethod(this, [this, generation, id, map] {
				mapLoaded(generation, id, map);
			}, Qt::QueuedConnection);
		}
		QMetaObject::invokeMethod(this, [this, generation] { mapsDone(generation); }, Qt::QueuedConnection);
	}));
	m_loader->start();
}

void SearchDialog::mapLoaded(int generation, int map_id, std::shared_ptr<const lcf::rpg::Map> map) {
	if (generation != m_generation || !m_searching || *m_stop) {
		return;
	}
	++m_mapsDone;

	// The map may have been opened or closed since the search started
	if (auto* scene = m_mainWindow.openedScene(map_id)) {
		m_searcher->map(map_id, scene->map());
	} else {
		if (!map) {
			map = m_project.project().loadMap(map_id);
		}
		if (map) {
			m_searcher->map(map_id, *map);
		}
	}
	addResults(m_searcher->take());
	m_status->setText(tr("Searching map %1 of %2... %n result(s)", nullptr, static_cast<int>(m_found.size()))
		.arg(m_mapsDone).arg(m_mapsTotal));
}

void SearchDialog::mapsDone(int generation) {
	if (generation != m_generation || !m_searching) {
		return;
	}
	if (!m_stop || !*m_stop) {
		if (m_searchScope.common_events) {
			m_searcher->commonEvents();
		}
		if (m_searchScope.troops) {
			m_searcher->troops();
		}
		if (m_searchScope.database) {
			m_searcher->database();
		}
		addResults(m_searcher->take());
	}
	finishSearch();
}

void SearchDialog::addResults(std::vector<ProjectSearch::Result> results) {
	if (results.empty()) {
		return;
	}
	const bool first = m_found.empty();
	QList<QTreeWidgetItem*> items;
	for (auto& r : results) {
		auto* item = new QTreeWidgetItem({r.location, r.line > 0 ? QString::number(r.line) : QString(), r.usage, r.text});
		item->setData(0, ResultRole, static_cast<int>(m_found.size()));
		item->setToolTip(0, r.location);
		item->setToolTip(3, r.text);
		items << item;
		m_found.push_back(std::move(r));
	}
	m_results->addTopLevelItems(items);
	if (first) {
		resizeColumns();
		m_results->setCurrentItem(m_results->topLevelItem(0));
	}
}

void SearchDialog::finishSearch() {
	const bool stopped = m_stop && *m_stop;
	m_searching = false;
	m_searcher.reset();
	m_searchButton->setText(tr("&Search"));
	resizeColumns();

	const QString subject = m_query.type == ProjectSearch::Query::Type::Reference
		? ProjectSearch::targetName(m_project, m_query.kind, m_query.id)
		: QString("\"%1\"").arg(m_query.text);
	const int count = static_cast<int>(m_found.size());
	m_status->setText((stopped ? tr("Stopped, %n result(s) for %1", nullptr, count)
		: tr("%n result(s) for %1", nullptr, count)).arg(subject)
		+ (m_found.empty() ? QString() : "  —  " + tr("Enter or double click opens a result, Ctrl+C copies it")));

	// Go to the results, unless the user is doing something else meanwhile
	auto* focus = QApplication::focusWidget();
	if (!m_found.empty() && (focus == m_searchButton || focus == m_text || focus == m_type
			|| focus == m_target || focus == m_target->lineEdit() || focus == m_access || focus == m_scope)) {
		m_results->setFocus();
	}
}

void SearchDialog::resizeColumns() {
	for (int column = 0; column < 3; ++column) {
		m_results->resizeColumnToContents(column);
	}
	m_results->setColumnWidth(0, std::min(m_results->columnWidth(0), width() / 2));
}

void SearchDialog::cancelSearch() {
	if (m_stop) {
		*m_stop = true;
	}
	if (m_loader) {
		m_loader->wait();
		m_loader.reset();
	}
	if (m_searching) {
		// Anything still queued belongs to the old search
		++m_generation;
		finishSearch();
	}
}

const ProjectSearch::Result* SearchDialog::resultOf(QTreeWidgetItem* item) const {
	if (!item) {
		return nullptr;
	}
	const auto index = static_cast<size_t>(item->data(0, ResultRole).toInt());
	return index < m_found.size() ? &m_found[index] : nullptr;
}

void SearchDialog::openResult(QTreeWidgetItem* item) {
	const auto* result = resultOf(item);
	if (!result) {
		return;
	}
	// Opened from a dialog, e.g. the database, everything else waits for it:
	// the event and database dialogs are closed (asking about the changes),
	// any other dialog, e.g. a command editor on top of them, first
	if (auto* modal = QApplication::activeModalWidget(); modal && modal != this) {
		// Back returns to the command shown in the dialog
		NavLocation origin;
		for (auto* commands : modal->findChildren<EventCommandsWidget*>()) {
			if (commands->isVisible() && commands->location().isValid()) {
				origin = commands->location();
				break;
			}
		}
		bool closed = false;
		if (auto* event_dialog = qobject_cast<EventDialog*>(modal)) {
			closed = event_dialog->closeForNavigation();
		} else if (auto* database_dialog = qobject_cast<DatabaseDialog*>(modal)) {
			closed = database_dialog->closeForNavigation();
		} else {
			m_status->setText(tr("Close \"%1\" to open the result.").arg(modal->windowTitle()));
			return;
		}
		if (closed) {
			// This dialog goes with its parent, the result opens once both are gone
			QTimer::singleShot(0, &m_mainWindow, [main_window = &m_mainWindow, result = *result, origin] {
				main_window->openSearchResult(result, origin);
			});
		}
		return;
	}
	m_mainWindow.openSearchResult(*result);
}

void SearchDialog::copyReferences(bool all) {
	QStringList lines;
	for (int i = 0; i < m_results->topLevelItemCount(); ++i) {
		auto* item = m_results->topLevelItem(i);
		if (all || item->isSelected()) {
			if (const auto* result = resultOf(item)) {
				lines << result->reference();
			}
		}
	}
	if (!lines.isEmpty()) {
		QGuiApplication::clipboard()->setText(lines.join('\n'));
	}
}

void SearchDialog::showContextMenu(const QPoint& pos) {
	auto* item = m_results->itemAt(pos);
	QMenu menu(this);
	if (item) {
		connect(menu.addAction(tr("Open")), &QAction::triggered, this, [this, item] { openResult(item); });
		auto* copy = menu.addAction(tr("Copy Reference"));
		copy->setShortcut(QKeySequence::Copy);
		connect(copy, &QAction::triggered, this, [this] { copyReferences(false); });
	}
	if (!m_found.empty()) {
		connect(menu.addAction(tr("Copy All Results")), &QAction::triggered, this, [this] { copyReferences(true); });
	}
	if (!menu.isEmpty()) {
		menu.exec(m_results->viewport()->mapToGlobal(pos));
	}
}
