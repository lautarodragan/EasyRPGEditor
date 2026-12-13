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

#include "enemy_group_widget.h"
#include "ui/event/battle_page_widget.h"
#include "ui/event/event_text.h"
#include "ui_enemy_group_widget.h"
#include "ui/event/event_page_widget.h"

EnemyGroupWidget::EnemyGroupWidget(ProjectData& project, QWidget *parent) :
	QWidget(parent),
	ui(new Ui::EnemyGroupWidget),
	m_project(project)
{
	ui->setupUi(this);
}

EnemyGroupWidget::~EnemyGroupWidget() {
	delete ui;
}

void EnemyGroupWidget::setData(lcf::rpg::Troop* troop) {
	m_current = troop ? troop : &m_dummy;

	ui->tabCommands->clear();
	for (auto& page : troop->pages) {
		auto* tab = new BattlePageWidget(this);
		tab->setEventPage(m_project, &page);
		const NavLocation origin{ NavLocation::Kind::Troop, 0, 0, 0, troop->ID, ui->tabCommands->count() + 1 };
		tab->setContext(tr("%1, page %2").arg(EventText::troopLocation(*troop)).arg(page.ID), origin);
		ui->tabCommands->addTab(tab, QString::number(page.ID));
	}

	this->setEnabled(m_current != nullptr);
}

void EnemyGroupWidget::selectPage(int page, int line) {
	if (page < 1 || page > ui->tabCommands->count()) {
		return;
	}
	ui->tabCommands->setCurrentIndex(page - 1);
	if (line > 0) {
		static_cast<BattlePageWidget*>(ui->tabCommands->widget(page - 1))->selectCommand(line - 1);
	}
}
