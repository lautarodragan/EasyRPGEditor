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

#include <QString>
#include <limits>
#include <vector>
#include <lcf/rpg/commonevent.h>
#include <lcf/rpg/event.h>
#include <lcf/rpg/eventcommand.h>
#include <lcf/rpg/troop.h>

class ProjectData;

/**
 * Plain text descriptions of events, meant to be pasted into bug reports.
 */
namespace EventText {
	/** e.g. Map 0028 "Asgars Schloss", event 0012 "Guard" at (14, 7) */
	QString mapEventLocation(const ProjectData& project, int map_id, const lcf::rpg::Event& event);

	/** e.g. Common event 0002 "Skelette beleben" */
	QString commonEventLocation(const lcf::rpg::CommonEvent& event);

	/** e.g. Troop 0003 "2 Slimes" */
	QString troopLocation(const lcf::rpg::Troop& troop);

	/** The command at index on one line (messages and comments are joined) */
	QString commandSummary(const std::vector<lcf::rpg::EventCommand>& commands, size_t index);

	/**
	 * The commands in [begin, end) as an indented listing with line numbers:
	 *
	 *   3  @> Branch if Switch [0012: Door] ON
	 *   4    @> Show Message: Hello
	 *          : second line
	 *   5    @>
	 *   6     : End
	 */
	QString commands(const std::vector<lcf::rpg::EventCommand>& commands,
		size_t begin = 0, size_t end = std::numeric_limits<size_t>::max());

	/** Conditions of an event page, e.g. Switch [0012: Door] ON, Timer 1 <= 0:30 */
	QString pageConditions(const ProjectData& project, const lcf::rpg::EventPage& page);

	/** Location, and per page its conditions, trigger, graphic and commands */
	QString mapEvent(const ProjectData& project, int map_id, const lcf::rpg::Event& event);
}
