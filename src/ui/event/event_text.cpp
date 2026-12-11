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

#include "event_text.h"
#include "common/dbstring.h"
#include "model/project_data.h"
#include "stringizer.h"
#include <QCoreApplication>
#include <QStringList>
#include <algorithm>

namespace {
using Cmd = lcf::rpg::EventCommand::Code;

QString tr(const char* text) {
	return QCoreApplication::translate("EventText", text);
}

QString id4(int id) {
	return QString("%1").arg(id, 4, 10, QChar('0'));
}

/** e.g. [0012: Door] */
QString named(int id, const QString& name) {
	return QString("[%1: %2]").arg(id4(id), name);
}

template<typename T>
QString nameOf(const std::vector<T>& list, int id) {
	if (id < 1 || id > static_cast<int>(list.size())) {
		return QString("<%1?>").arg(id);
	}
	return ToQString(list[id - 1].name);
}

QString mapName(const ProjectData& project, int map_id) {
	for (const auto& info : project.treeMap().maps) {
		if (info.ID == map_id) {
			return ToQString(info.name);
		}
	}
	return QString("<%1?>").arg(map_id);
}

/** Additional lines of a message or comment */
Cmd continuationCode(Cmd code) {
	switch (code) {
		case Cmd::ShowMessage: return Cmd::ShowMessage_2;
		case Cmd::Comment: return Cmd::Comment_2;
		default: return Cmd::END;
	}
}

size_t commandEnd(const std::vector<lcf::rpg::EventCommand>& commands, size_t index) {
	size_t end = index + 1;
	const Cmd continuation = continuationCode(static_cast<Cmd>(commands[index].code));
	if (continuation != Cmd::END) {
		while (end < commands.size() && static_cast<Cmd>(commands[end].code) == continuation) {
			++end;
		}
	}
	return end;
}

/** The lines of a command, the first one is the command name */
QStringList commandLines(const std::vector<lcf::rpg::EventCommand>& commands, size_t index) {
	QStringList lines;
	for (size_t i = index; i < commandEnd(commands, index); ++i) {
		for (const QString& line : Stringizer::stringize(commands[i]).split('\n')) {
			lines << line.trimmed();
		}
	}
	return lines;
}

/** Lines that label a part of a block, RPG Maker shows them with ":" instead of "@>" */
bool isBlockLabel(Cmd code) {
	switch (code) {
		case Cmd::ShowChoiceOption:
		case Cmd::ShowChoiceEnd:
		case Cmd::VictoryHandler:
		case Cmd::EscapeHandler:
		case Cmd::DefeatHandler:
		case Cmd::EndBattle:
		case Cmd::Transaction:
		case Cmd::NoTransaction:
		case Cmd::EndShop:
		case Cmd::Stay:
		case Cmd::NoStay:
		case Cmd::EndInn:
		case Cmd::ElseBranch:
		case Cmd::EndBranch:
		case Cmd::EndLoop:
		case Cmd::ElseBranch_B:
		case Cmd::EndBranch_B:
			return true;
		default:
			return false;
	}
}

QString rightTrimmed(QString text) {
	while (text.endsWith(' ')) {
		text.chop(1);
	}
	return text;
}

QString time(int seconds) {
	return QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
}

QString triggerName(int trigger) {
	switch (trigger) {
		case lcf::rpg::EventPage::Trigger_action: return tr("Action Button");
		case lcf::rpg::EventPage::Trigger_touched: return tr("Player Touch");
		case lcf::rpg::EventPage::Trigger_collision: return tr("Event Touch");
		case lcf::rpg::EventPage::Trigger_auto_start: return tr("Autorun");
		case lcf::rpg::EventPage::Trigger_parallel: return tr("Parallel Process");
		default: return QString("<%1?>").arg(trigger);
	}
}

QString layerName(int layer) {
	switch (layer) {
		case lcf::rpg::EventPage::Layers_below: return tr("Below Hero");
		case lcf::rpg::EventPage::Layers_same: return tr("Same Level as Hero");
		case lcf::rpg::EventPage::Layers_above: return tr("Above Hero");
		default: return QString("<%1?>").arg(layer);
	}
}
}

QString EventText::mapEventLocation(const ProjectData& project, int map_id, const lcf::rpg::Event& event) {
	return tr("Map %1 \"%2\", event %3 \"%4\" at (%5, %6)")
		.arg(id4(map_id), mapName(project, map_id), id4(event.ID), ToQString(event.name))
		.arg(event.x).arg(event.y);
}

QString EventText::commonEventLocation(const lcf::rpg::CommonEvent& event) {
	return tr("Common event %1 \"%2\"").arg(id4(event.ID), ToQString(event.name));
}

QString EventText::troopLocation(const lcf::rpg::Troop& troop) {
	return tr("Troop %1 \"%2\"").arg(id4(troop.ID), ToQString(troop.name));
}

QString EventText::commandSummary(const std::vector<lcf::rpg::EventCommand>& commands, size_t index) {
	if (index >= commands.size()) {
		return {};
	}
	QStringList lines = commandLines(commands, index);
	// "Show Message:" followed by the text
	QString text = lines.takeFirst();
	if (!lines.isEmpty()) {
		text += " " + lines.join(" / ");
	}
	return text;
}

QString EventText::commands(const std::vector<lcf::rpg::EventCommand>& commands, size_t begin, size_t end) {
	end = std::min(end, commands.size());
	const int width = QString::number(end).size();

	QStringList out;
	for (size_t i = begin; i < end; i = commandEnd(commands, i)) {
		const QString indent = QString("  ").repeated(std::max(0, commands[i].indent));
		const QString number = QString("%1").arg(i + 1, width);
		const QString blank = QString(width, ' ');

		const QStringList lines = commandLines(commands, i);
		// An empty line (the end of a block) is shown as a bare "@>", like RPG Maker does
		const QString marker = isBlockLabel(static_cast<Cmd>(commands[i].code)) ? " :" : "@>";
		out << rightTrimmed(QString("%1  %2%3 %4").arg(number, indent, marker, lines.first()));
		for (int l = 1; l < lines.size(); ++l) {
			out << rightTrimmed(QString("%1  %2   : %3").arg(blank, indent, lines[l]));
		}
	}
	return out.join('\n');
}

QString EventText::pageConditions(const ProjectData& project, const lcf::rpg::EventPage& page) {
	const auto& db = project.database();
	const auto& cond = page.condition;
	const bool is2k3 = db.system.ldb_id == 2003;

	QStringList parts;
	if (cond.flags.switch_a) {
		parts << tr("Switch %1 ON").arg(named(cond.switch_a_id, nameOf(db.switches, cond.switch_a_id)));
	}
	if (cond.flags.switch_b) {
		parts << tr("Switch %1 ON").arg(named(cond.switch_b_id, nameOf(db.switches, cond.switch_b_id)));
	}
	if (cond.flags.variable) {
		static const char* ops[] = { "=", ">=", "<=", ">", "<", "!=" };
		// RPG Maker 2000 always compares with >=
		const int op = is2k3 ? cond.compare_operator : 1;
		parts << tr("Variable %1 %2 %3")
			.arg(named(cond.variable_id, nameOf(db.variables, cond.variable_id)))
			.arg(op >= 0 && op < 6 ? ops[op] : "?")
			.arg(cond.variable_value);
	}
	if (cond.flags.item) {
		parts << tr("Party has item %1").arg(named(cond.item_id, nameOf(db.items, cond.item_id)));
	}
	if (cond.flags.actor) {
		parts << tr("Actor %1 in party").arg(named(cond.actor_id, nameOf(db.actors, cond.actor_id)));
	}
	if (cond.flags.timer) {
		parts << tr("Timer 1 <= %1").arg(time(cond.timer_sec));
	}
	if (cond.flags.timer2) {
		parts << tr("Timer 2 <= %1").arg(time(cond.timer2_sec));
	}

	return parts.isEmpty() ? tr("None") : parts.join(", ");
}

QString EventText::mapEvent(const ProjectData& project, int map_id, const lcf::rpg::Event& event) {
	QStringList out;
	out << mapEventLocation(project, map_id, event);

	for (size_t p = 0; p < event.pages.size(); ++p) {
		const auto& page = event.pages[p];

		QString graphic;
		if (!page.character_name.empty()) {
			graphic = QString("\"%1\" #%2").arg(ToQString(page.character_name)).arg(page.character_index + 1);
		} else if (page.character_index != 0) {
			graphic = tr("Tile %1").arg(page.character_index);
		} else {
			graphic = tr("None");
		}

		out << QString();
		out << tr("Page %1").arg(p + 1);
		out << tr("Conditions: %1").arg(pageConditions(project, page));
		out << tr("Trigger: %1, %2").arg(triggerName(page.trigger), layerName(page.layer));
		out << tr("Graphic: %1").arg(graphic);
		if (page.event_commands.empty()) {
			out << tr("Commands: None");
		} else {
			out << tr("Commands:");
			out << commands(page.event_commands);
		}
	}

	return out.join('\n');
}
