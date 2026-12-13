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
#include <optional>
#include <vector>
#include <lcf/rpg/eventcommand.h>
#include <lcf/rpg/eventpagecondition.h>
#include <lcf/rpg/trooppagecondition.h>

/**
 * What switches, variables, items, common events and maps an event command
 * (or a page condition) uses, and how. The parameter layouts follow the
 * interpreter of EasyRPG Player for RPG Maker 2000/2003 (no patches).
 */
namespace EventReferences {
	enum class Kind {
		Switch,
		Variable,
		Item,
		CommonEvent,
		Map
	};

	enum class Access {
		/** The value is checked or used, e.g. a condition or an operand */
		Read,
		/** The value is changed */
		Write,
		/** A common event is called */
		Call,
		/** The map is the destination of a teleport, vehicle or escape */
		Teleport,
		/** Any other use, e.g. an item sold in a shop */
		Use
	};

	struct Reference {
		Kind kind;
		/** first..last, a range of switches or variables has last > first */
		int first;
		int last;
		Access access;

		bool matches(Kind k, int id) const {
			return kind == k && id >= first && id <= last;
		}
	};

	std::vector<Reference> ofCommand(const lcf::rpg::EventCommand& command);
	std::vector<Reference> ofCondition(const lcf::rpg::EventPageCondition& condition);
	std::vector<Reference> ofCondition(const lcf::rpg::TroopPageCondition& condition);

	/** e.g. "Read", "Write" */
	QString accessName(Access access);

	struct Destination {
		int map_id;
		int x;
		int y;

		bool operator==(const Destination&) const = default;
	};

	/**
	 * The fixed location a command sends the party (or a vehicle) to:
	 * Teleport, Escape Target, Teleport Targets (add) and Set Vehicle Location
	 * when the location doesn't come from variables.
	 */
	std::optional<Destination> destination(const lcf::rpg::EventCommand& command);
}
