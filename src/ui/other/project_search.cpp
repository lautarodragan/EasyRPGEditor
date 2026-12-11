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

#include "project_search.h"
#include "common/dbstring.h"
#include "model/project_data.h"
#include "stringizer.h"
#include "ui/event/event_text.h"

#include <QCoreApplication>
#include <QStringList>

namespace ProjectSearch {

namespace {

using EventReferences::Access;
using EventReferences::Kind;
using EventReferences::Reference;
using Place = Result::Place;

QString tr(const char* text, int n = -1) {
	return QCoreApplication::translate("ProjectSearch", text, nullptr, n);
}

QString id4(int id) {
	return QString::number(id).rightJustified(4, '0');
}

} // namespace

class SearcherImpl {
public:
	SearcherImpl(const ProjectData& project, const Query& query) :
		m_project(project), m_query(query) {}

	/** Usages of the reference searched for, empty when there are none */
	QStringList usages(const std::vector<Reference>& refs) const {
		QStringList list;
		for (const auto& ref : refs) {
			if (!ref.matches(m_query.kind, m_query.id)) {
				continue;
			}
			if (m_query.access && *m_query.access != ref.access) {
				continue;
			}
			const QString name = EventReferences::accessName(ref.access);
			if (!list.contains(name)) {
				list << name;
			}
		}
		return list;
	}

	bool usedBy(Access access) const {
		return !m_query.access || *m_query.access == access;
	}

	bool textMatches(const QString& text) const {
		return !m_query.text.isEmpty() && text.contains(m_query.text, Qt::CaseInsensitive);
	}

	/** Searches the commands, base has the place and location of the results */
	void commands(const std::vector<lcf::rpg::EventCommand>& commands, const Result& base) {
		if (m_query.type == Query::Type::EventName) {
			return;
		}
		for (size_t i = 0; i < commands.size(); ++i) {
			QString usage;
			if (m_query.type == Query::Type::Reference) {
				const QStringList list = usages(EventReferences::ofCommand(commands[i]));
				if (list.isEmpty()) {
					continue;
				}
				usage = list.join(", ");
			} else if (!textMatches(Stringizer::stringize(commands[i]))) {
				continue;
			}

			Result r = base;
			r.line = static_cast<int>(i) + 1;
			r.usage = usage;
			r.text = m_query.type == Query::Type::Text
				? Stringizer::stringize(commands[i]).simplified()
				: EventText::commandSummary(commands, i);
			m_results.push_back(std::move(r));
		}
	}

	/** Searches the page conditions, text describes them */
	void condition(const std::vector<Reference>& refs, const Result& base, const QString& text) {
		if (m_query.type != Query::Type::Reference) {
			return;
		}
		const QStringList list = usages(refs);
		if (list.isEmpty()) {
			return;
		}
		Result r = base;
		r.usage = list.join(", ");
		r.text = text;
		m_results.push_back(std::move(r));
	}

	/** An event found by name */
	void named(const QString& name, const Result& base, const QString& text) {
		if (m_query.type != Query::Type::EventName || !textMatches(name)) {
			return;
		}
		Result r = base;
		r.text = text;
		m_results.push_back(std::move(r));
	}

	void map(int map_id, const lcf::rpg::Map& map) {
		for (const auto& event : map.events) {
			Result base;
			base.place = Place::MapEvent;
			base.map_id = map_id;
			base.id = event.ID;
			const QString location = EventText::mapEventLocation(m_project, map_id, event);
			base.location = location;
			named(ToQString(event.name), base, tr("%n page(s)", static_cast<int>(event.pages.size())));

			for (size_t i = 0; i < event.pages.size(); ++i) {
				const auto& page = event.pages[i];
				base.page = static_cast<int>(i) + 1;
				base.location = tr("%1, page %2").arg(location).arg(base.page);
				condition(EventReferences::ofCondition(page.condition), base,
					tr("Page conditions: %1").arg(EventText::pageConditions(m_project, page)));
				commands(page.event_commands, base);
			}
		}
	}

	void commonEvents() {
		for (const auto& event : m_project.database().commonevents) {
			Result base;
			base.place = Place::CommonEvent;
			base.id = event.ID;
			base.location = EventText::commonEventLocation(event);
			named(ToQString(event.name), base, tr("Common event"));

			// Automatic and parallel common events run while their switch is ON
			if (event.trigger != lcf::rpg::CommonEvent::Trigger_call && event.switch_flag) {
				condition({{Kind::Switch, event.switch_id, event.switch_id, Access::Read}}, base,
					tr("Trigger switch"));
			}
			commands(event.event_commands, base);
		}
	}

	void troops() {
		for (const auto& troop : m_project.database().troops) {
			Result base;
			base.place = Place::Troop;
			base.id = troop.ID;
			const QString location = EventText::troopLocation(troop);
			base.location = location;
			named(ToQString(troop.name), base, tr("Troop"));

			for (size_t i = 0; i < troop.pages.size(); ++i) {
				const auto& page = troop.pages[i];
				base.page = static_cast<int>(i) + 1;
				base.location = tr("%1, page %2").arg(location).arg(base.page);
				condition(EventReferences::ofCondition(page.condition), base, tr("Page conditions"));
				commands(page.event_commands, base);
			}
		}
	}

	/** Items, skills and enemies that use switches */
	void database() {
		if (m_query.type != Query::Type::Reference || m_query.kind != Kind::Switch) {
			return;
		}
		const auto& db = m_project.database();
		auto entry = [](const QString& type, const QString& type_name, int id, const QString& name) {
			Result r;
			r.place = Place::Database;
			r.entry_type = type;
			r.id = id;
			r.location = QString("%1 %2 \"%3\"").arg(type_name, id4(id), name);
			return r;
		};
		auto add = [this](Result r, Access access, const QString& text) {
			if (!usedBy(access)) {
				return;
			}
			r.usage = EventReferences::accessName(access);
			r.text = text;
			m_results.push_back(std::move(r));
		};
		const int id = m_query.id;

		for (const auto& item : db.items) {
			if (item.type == lcf::rpg::Item::Type_switch && item.switch_id == id) {
				add(entry("Item", tr("Item"), item.ID, ToQString(item.name)), Access::Write, tr("Turns the switch ON"));
			}
		}
		for (const auto& skill : db.skills) {
			if (skill.type == lcf::rpg::Skill::Type_switch && skill.switch_id == id) {
				add(entry("Skill", tr("Skill"), skill.ID, ToQString(skill.name)), Access::Write, tr("Turns the switch ON"));
			}
		}
		for (const auto& enemy : db.enemies) {
			const Result base = entry("Enemy", tr("Enemy"), enemy.ID, ToQString(enemy.name));
			for (size_t i = 0; i < enemy.actions.size(); ++i) {
				const auto& action = enemy.actions[i];
				const int n = static_cast<int>(i) + 1;
				if (action.condition_type == lcf::rpg::EnemyAction::ConditionType_switch && action.switch_id == id) {
					add(base, Access::Read, tr("Condition of action %1").arg(n));
				}
				if (action.switch_on && action.switch_on_id == id) {
					add(base, Access::Write, tr("Action %1 turns the switch ON").arg(n));
				}
				if (action.switch_off && action.switch_off_id == id) {
					add(base, Access::Write, tr("Action %1 turns the switch OFF").arg(n));
				}
			}
		}
	}

	std::vector<Result> take() {
		return std::move(m_results);
	}

private:
	const ProjectData& m_project;
	const Query m_query;
	std::vector<Result> m_results;
};

Searcher::Searcher(const ProjectData& project, const Query& query) :
	m_impl(std::make_unique<SearcherImpl>(project, query)) {}

Searcher::~Searcher() = default;

void Searcher::map(int map_id, const lcf::rpg::Map& map) {
	m_impl->map(map_id, map);
}

void Searcher::commonEvents() {
	m_impl->commonEvents();
}

void Searcher::troops() {
	m_impl->troops();
}

void Searcher::database() {
	m_impl->database();
}

std::vector<Result> Searcher::take() {
	return m_impl->take();
}

std::vector<int> mapIds(const ProjectData& project, const Scope& scope) {
	std::vector<int> ids;
	if (!scope.maps) {
		return ids;
	}
	for (const auto& info : project.treeMap().maps) {
		// 0 is the project, areas have no file
		if (info.ID > 0 && info.type == lcf::rpg::TreeMap::MapType_map
				&& (scope.map_id == 0 || scope.map_id == info.ID)) {
			ids.push_back(info.ID);
		}
	}
	return ids;
}

QString targetName(const ProjectData& project, Kind kind, int id) {
	const auto& db = project.database();
	auto find = [id](const auto& list) -> QString {
		for (const auto& entry : list) {
			if (entry.ID == id) {
				return ToQString(entry.name);
			}
		}
		return {};
	};
	QString type, name;
	switch (kind) {
		case Kind::Switch:
			type = tr("Switch");
			name = find(db.switches);
			break;
		case Kind::Variable:
			type = tr("Variable");
			name = find(db.variables);
			break;
		case Kind::Item:
			type = tr("Item");
			name = find(db.items);
			break;
		case Kind::CommonEvent:
			type = tr("Common event");
			name = find(db.commonevents);
			break;
		case Kind::Map:
			type = tr("Map");
			name = find(project.treeMap().maps);
			break;
	}
	return QString("%1 [%2: %3]").arg(type, id4(id), name);
}

QString Result::reference() const {
	QString ref = location;
	if (line > 0) {
		ref += tr(", line %1").arg(line);
	}
	return text.isEmpty() ? ref : ref + ": " + text;
}

std::vector<Result> search(const ProjectData& project, const Query& query, const Scope& scope,
		const MapLoader& load_map, const Progress& progress) {
	Searcher searcher(project, query);

	const std::vector<int> ids = mapIds(project, scope);
	for (size_t i = 0; i < ids.size(); ++i) {
		if (progress && !progress(static_cast<int>(i), static_cast<int>(ids.size()))) {
			return searcher.take();
		}
		if (auto map = load_map(ids[i])) {
			searcher.map(ids[i], *map);
		}
	}

	if (scope.common_events) {
		searcher.commonEvents();
	}
	if (scope.troops) {
		searcher.troops();
	}
	if (scope.database) {
		searcher.database();
	}

	return searcher.take();
}

} // namespace ProjectSearch
