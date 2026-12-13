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

#include "event_references.h"

#include <QCoreApplication>

namespace EventReferences {

namespace {

using Cmd = lcf::rpg::EventCommand::Code;

class Collector {
public:
	explicit Collector(const lcf::rpg::EventCommand& command) : m_command(command) {}

	/** Parameter at index, 0 when the command is too short */
	int p(size_t index) const {
		return index < m_command.parameters.size() ? m_command.parameters[index] : 0;
	}

	void add(Kind kind, int first, int last, Access access) {
		if (first <= 0 || last < first) {
			return;
		}
		m_refs.push_back({kind, first, last, access});
	}

	void add(Kind kind, int id, Access access) {
		add(kind, id, id, access);
	}

	/** Variable at index read when the mode is 1 (value from a variable) */
	void varIf(int mode, size_t index) {
		if (mode == 1) {
			add(Kind::Variable, p(index), Access::Read);
		}
	}

	/** Actor selection: 0 party, 1 actor, 2 actor from a variable */
	void actor(size_t mode_index = 0) {
		if (p(mode_index) == 2) {
			add(Kind::Variable, p(mode_index + 1), Access::Read);
		}
	}

	std::vector<Reference> take() {
		return std::move(m_refs);
	}

private:
	const lcf::rpg::EventCommand& m_command;
	std::vector<Reference> m_refs;
};

} // namespace

std::vector<Reference> ofCommand(const lcf::rpg::EventCommand& command) {
	Collector c(command);
	auto p = [&c](size_t index) { return c.p(index); };

	switch (static_cast<Cmd>(command.code)) {
		case Cmd::InputNumber:
			c.add(Kind::Variable, p(1), Access::Write);
			break;
		case Cmd::ControlSwitches:
			if (p(0) == 0) {
				c.add(Kind::Switch, p(1), Access::Write);
			} else if (p(0) == 1) {
				c.add(Kind::Switch, p(1), p(2), Access::Write);
			} else if (p(0) == 2) {
				c.add(Kind::Variable, p(1), Access::Read);
			}
			break;
		case Cmd::ControlVars:
			if (p(0) == 0) {
				c.add(Kind::Variable, p(1), Access::Write);
			} else if (p(0) == 1) {
				c.add(Kind::Variable, p(1), p(2), Access::Write);
			} else if (p(0) == 2) {
				c.add(Kind::Variable, p(1), Access::Read);
			}
			if (p(4) == 1 || p(4) == 2) {
				c.add(Kind::Variable, p(5), Access::Read);
			} else if (p(4) == 4) {
				c.add(Kind::Item, p(5), Access::Read);
			}
			break;
		case Cmd::TimerOperation:
			if (p(0) == 0) {
				c.varIf(p(1), 2);
			}
			break;
		case Cmd::ChangeGold:
			c.varIf(p(1), 2);
			break;
		case Cmd::ChangeItems:
			if (p(1) == 0) {
				c.add(Kind::Item, p(2), Access::Write);
			} else {
				c.add(Kind::Variable, p(2), Access::Read);
			}
			c.varIf(p(3), 4);
			break;
		case Cmd::ChangePartyMembers:
			c.varIf(p(1), 2);
			break;
		case Cmd::ChangeExp:
		case Cmd::ChangeLevel:
		case Cmd::ChangeSkills:
		case Cmd::ChangeHP:
		case Cmd::ChangeSP:
			c.actor();
			c.varIf(p(3), 4);
			break;
		case Cmd::ChangeParameters:
			c.actor();
			c.varIf(p(4), 5);
			break;
		case Cmd::ChangeEquipment:
			c.actor();
			if (p(2) == 0) {
				if (p(3) == 1) {
					c.add(Kind::Variable, p(4), Access::Read);
				} else {
					c.add(Kind::Item, p(4), Access::Write);
				}
			}
			break;
		case Cmd::ChangeCondition:
		case Cmd::FullHeal:
			c.actor();
			break;
		case Cmd::SimulatedAttack:
			c.actor();
			if (p(6) != 0) {
				c.add(Kind::Variable, p(7), Access::Write);
			}
			break;
		case Cmd::EnemyEncounter:
			c.varIf(p(0), 1);
			break;
		case Cmd::OpenShop:
			for (size_t i = 4; i < command.parameters.size(); ++i) {
				c.add(Kind::Item, p(i), Access::Use);
			}
			break;
		case Cmd::Teleport:
			c.add(Kind::Map, p(0), Access::Teleport);
			break;
		case Cmd::MemorizeLocation:
			for (size_t i = 0; i < 3; ++i) {
				c.add(Kind::Variable, p(i), Access::Write);
			}
			break;
		case Cmd::RecallToLocation:
			for (size_t i = 0; i < 3; ++i) {
				c.add(Kind::Variable, p(i), Access::Read);
			}
			break;
		case Cmd::SetVehicleLocation:
			if (p(1) == 0) {
				c.add(Kind::Map, p(2), Access::Teleport);
			} else {
				for (size_t i = 2; i < 5; ++i) {
					c.varIf(p(1), i);
				}
			}
			break;
		case Cmd::ChangeEventLocation:
			c.varIf(p(1), 2);
			c.varIf(p(1), 3);
			break;
		case Cmd::StoreTerrainID:
		case Cmd::StoreEventID:
			c.varIf(p(0), 1);
			c.varIf(p(0), 2);
			c.add(Kind::Variable, p(3), Access::Write);
			break;
		case Cmd::ShowPicture:
		case Cmd::MovePicture:
			c.varIf(p(1) & 0xFF, 2);
			c.varIf(p(1) & 0xFF, 3);
			break;
		case Cmd::PlayMovie:
			c.varIf(p(0), 1);
			c.varIf(p(0), 2);
			break;
		case Cmd::KeyInputProc:
			c.add(Kind::Variable, p(0), Access::Write);
			// RPG Maker 2003: the time until a key was pressed
			if (command.parameters.size() > 8 && p(8) != 0) {
				c.add(Kind::Variable, p(7), Access::Write);
			}
			break;
		case Cmd::TeleportTargets:
			if (p(0) == 0) {
				c.add(Kind::Map, p(1), Access::Teleport);
				if (p(4) != 0) {
					c.add(Kind::Switch, p(5), Access::Write);
				}
			}
			break;
		case Cmd::EscapeTarget:
			c.add(Kind::Map, p(0), Access::Teleport);
			if (p(3) != 0) {
				c.add(Kind::Switch, p(4), Access::Write);
			}
			break;
		case Cmd::ConditionalBranch:
			switch (p(0)) {
				case 0:
					c.add(Kind::Switch, p(1), Access::Read);
					break;
				case 1:
					c.add(Kind::Variable, p(1), Access::Read);
					c.varIf(p(2) != 0 ? 1 : 0, 3);
					break;
				case 4:
					c.add(Kind::Item, p(1), Access::Read);
					break;
				case 5:
					// Actor has the item equipped
					if (p(2) == 5) {
						c.add(Kind::Item, p(3), Access::Read);
					}
					break;
			}
			break;
		case Cmd::ConditionalBranch_B:
			if (p(0) == 0) {
				c.add(Kind::Switch, p(1), Access::Read);
			} else if (p(0) == 1) {
				c.add(Kind::Variable, p(1), Access::Read);
				c.varIf(p(2) != 0 ? 1 : 0, 3);
			}
			break;
		case Cmd::CallEvent:
			if (p(0) == 0) {
				c.add(Kind::CommonEvent, p(1), Access::Call);
			} else if (p(0) == 2) {
				c.add(Kind::Variable, p(1), Access::Read);
				c.add(Kind::Variable, p(2), Access::Read);
			}
			break;
		case Cmd::CallCommonEvent:
			c.add(Kind::CommonEvent, p(0), Access::Call);
			break;
		case Cmd::ChangeMonsterHP:
		case Cmd::ChangeMonsterMP:
			c.varIf(p(2), 3);
			break;
		default:
			break;
	}

	return c.take();
}

std::vector<Reference> ofCondition(const lcf::rpg::EventPageCondition& condition) {
	std::vector<Reference> refs;
	if (condition.flags.switch_a) {
		refs.push_back({Kind::Switch, condition.switch_a_id, condition.switch_a_id, Access::Read});
	}
	if (condition.flags.switch_b) {
		refs.push_back({Kind::Switch, condition.switch_b_id, condition.switch_b_id, Access::Read});
	}
	if (condition.flags.variable) {
		refs.push_back({Kind::Variable, condition.variable_id, condition.variable_id, Access::Read});
	}
	if (condition.flags.item) {
		refs.push_back({Kind::Item, condition.item_id, condition.item_id, Access::Read});
	}
	return refs;
}

std::vector<Reference> ofCondition(const lcf::rpg::TroopPageCondition& condition) {
	std::vector<Reference> refs;
	if (condition.flags.switch_a) {
		refs.push_back({Kind::Switch, condition.switch_a_id, condition.switch_a_id, Access::Read});
	}
	if (condition.flags.switch_b) {
		refs.push_back({Kind::Switch, condition.switch_b_id, condition.switch_b_id, Access::Read});
	}
	if (condition.flags.variable) {
		refs.push_back({Kind::Variable, condition.variable_id, condition.variable_id, Access::Read});
	}
	return refs;
}

QString accessName(Access access) {
	switch (access) {
		case Access::Read:
			return QCoreApplication::translate("EventReferences", "Read");
		case Access::Write:
			return QCoreApplication::translate("EventReferences", "Write");
		case Access::Call:
			return QCoreApplication::translate("EventReferences", "Call");
		case Access::Teleport:
			return QCoreApplication::translate("EventReferences", "Teleport");
		case Access::Use:
			return QCoreApplication::translate("EventReferences", "Use");
	}
	return {};
}

} // namespace EventReferences

std::optional<EventReferences::Destination> EventReferences::destination(const lcf::rpg::EventCommand& cmd) {
	using Cmd = lcf::rpg::EventCommand::Code;
	auto p = [&cmd](size_t i) { return i < cmd.parameters.size() ? cmd.parameters[i] : 0; };
	switch (static_cast<Cmd>(cmd.code)) {
		case Cmd::Teleport:
		case Cmd::EscapeTarget:
			return Destination{p(0), p(1), p(2)};
		case Cmd::SetVehicleLocation:
			// 1: the location comes from variables
			if (p(1) == 0) {
				return Destination{p(2), p(3), p(4)};
			}
			return std::nullopt;
		case Cmd::TeleportTargets:
			// 1: removes the target
			if (p(0) == 0) {
				return Destination{p(1), p(2), p(3)};
			}
			return std::nullopt;
		default:
			return std::nullopt;
	}
}
