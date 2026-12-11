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
#include <functional>
#include <memory>
#include <optional>
#include <vector>
#include <lcf/rpg/map.h>
#include "model/event_references.h"

class ProjectData;

/**
 * Searches the events of a project: map events, common events and troops,
 * plus the database entries that use switches (items, skills, enemies).
 */
namespace ProjectSearch {
	struct Query {
		enum class Type {
			/** Commands and conditions using a switch, variable, item, common event or map */
			Reference,
			/** Events whose name contains the text */
			EventName,
			/** Commands whose text contains the text, e.g. a message */
			Text
		};

		Type type = Type::Reference;
		EventReferences::Kind kind = EventReferences::Kind::Switch;
		int id = 0;
		/** Only this kind of use, e.g. only the commands that change a variable */
		std::optional<EventReferences::Access> access;
		QString text;
	};

	struct Scope {
		bool maps = true;
		/** Only this map when not 0 */
		int map_id = 0;
		bool common_events = true;
		bool troops = true;
		bool database = true;
	};

	struct Result {
		enum class Place {
			MapEvent,
			CommonEvent,
			Troop,
			/** An item, skill or enemy, see entry_type */
			Database
		};

		Place place = Place::MapEvent;
		int map_id = 0;
		/** The map event, common event, troop or database entry */
		int id = 0;
		/** 1-based, 0 when it doesn't belong to a page */
		int page = 0;
		/** 1-based, 0 when it's not a command, e.g. the page conditions */
		int line = 0;
		/** "Item", "Skill" or "Enemy" for Place::Database */
		QString entry_type;
		/** e.g. Map 0028 "Asgars Schloss", event 0012 "Guard" at (14, 7), page 2 */
		QString location;
		/** e.g. Read, Write */
		QString usage;
		/** The command or what uses it, e.g. "Page conditions" */
		QString text;

		/** location, line N: text, to paste into a bug report */
		QString reference() const;
	};

	/** Gives the map with the id, the open map with its unsaved changes or the file */
	using MapLoader = std::function<std::shared_ptr<const lcf::rpg::Map>(int map_id)>;
	/** Called before each map is searched, return false to stop the search */
	using Progress = std::function<bool(int done, int total)>;

	/** e.g. Switch [0033: Night], Map [0028: Castle] */
	QString targetName(const ProjectData& project, EventReferences::Kind kind, int id);

	/** The maps to search, in the order of the map tree */
	std::vector<int> mapIds(const ProjectData& project, const Scope& scope);

	class SearcherImpl;

	/**
	 * Searches piece by piece, e.g. each map as it's loaded.
	 * Uses the names of the live database (Stringizer), so it belongs to the UI thread.
	 */
	class Searcher {
	public:
		Searcher(const ProjectData& project, const Query& query);
		~Searcher();

		void map(int map_id, const lcf::rpg::Map& map);
		void commonEvents();
		void troops();
		/** Items, skills and enemies that use switches */
		void database();
		/** The results found since the last call */
		std::vector<Result> take();

	private:
		std::unique_ptr<SearcherImpl> m_impl;
	};

	/** Searches everything at once, in the calling thread */
	std::vector<Result> search(const ProjectData& project, const Query& query, const Scope& scope,
		const MapLoader& load_map, const Progress& progress = {});
}
