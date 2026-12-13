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

/**
 * A place in the project the editor can go to, for the navigation history
 * (Back/Forward). Ids, pages and lines are 1-based, 0 means none.
 */
struct NavLocation {
	enum class Kind {
		None,
		/** A tile on a map, the map is open in the editor */
		Map,
		/** A command in the event dialog of a map event */
		MapEvent,
		/** A command of a common event in the database */
		CommonEvent,
		/** A command of a battle event page in the database */
		Troop
	};

	Kind kind = Kind::None;
	int map_id = 0;
	int x = 0;
	int y = 0;
	/** Event, common event or troop */
	int id = 0;
	int page = 0;
	int line = 0;

	bool isValid() const { return kind != Kind::None; }
	bool operator==(const NavLocation&) const = default;

	static NavLocation map(int map_id, int x, int y) {
		return { Kind::Map, map_id, x, y };
	}
};
