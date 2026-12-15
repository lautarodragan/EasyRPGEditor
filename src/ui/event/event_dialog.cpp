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

#include "event_dialog.h"
#include "ui_event_dialog.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QLayout>
#include <QTabBar>
#include <QLabel>
#include <QToolButton>
#include <QButtonGroup>
#include <QTimer>
#include <QScreen>
#include "event_page_widget.h"
#include "core.h"
#include "common/dbstring.h"


EventDialog::EventDialog(ProjectData& project, QWidget *parent) :
	QDialog(parent),
	ui(new Ui::EventDialog),
	m_project(project)
{
	ui->setupUi(this);
	lst_result = QDialogButtonBox::Cancel;
	connect(ui->buttonBox->button(QDialogButtonBox::Ok),
			SIGNAL(clicked()),
			this,
			SLOT(ok()));
	connect(ui->buttonBox->button(QDialogButtonBox::Apply),
			SIGNAL(clicked()),
			this,
			SLOT(apply()));
}

EventDialog::~EventDialog()
{
	delete ui;
}

int EventDialog::edit(QWidget *parent, lcf::rpg::Event& event, ProjectData& project, const QString& location,
		int page, int line, int map_id)
{
	// FIXME: Use WidgetAsDialogWrapper instead of this function
	EventDialog dlg(project, parent);
	dlg.m_location = location;
	dlg.m_map_id = map_id;
	dlg.setEvent(event);
	dlg.selectPage(page, line);
	dlg.exec();
	if (dlg.lst_result != QDialogButtonBox::Cancel)
		event = dlg.getEvent();
	return dlg.lst_result;
}

bool EventDialog::equalEvents(const lcf::rpg::Event &e1, const lcf::rpg::Event &e2)
{
#define chk(property) if (e1.property != e2.property) return false
	if (e1.ID != e2.ID) return false; //Prevents warning
	chk(name);
	chk(x);
	chk(y);
	chk(pages.size());
	for (unsigned int i = 0; i < e1.pages.size(); i++)
	{
		chk(pages[i].condition.flags.switch_a);
		chk(pages[i].condition.flags.switch_b);
		chk(pages[i].condition.flags.variable);
		chk(pages[i].condition.flags.item);
		chk(pages[i].condition.flags.actor);
		chk(pages[i].condition.flags.timer);
		chk(pages[i].condition.flags.timer2);
		chk(pages[i].condition.switch_a_id);
		chk(pages[i].condition.switch_b_id);
		chk(pages[i].condition.variable_id);
		chk(pages[i].condition.variable_value);
		chk(pages[i].condition.item_id);
		chk(pages[i].condition.actor_id);
		chk(pages[i].condition.timer_sec);
		chk(pages[i].condition.timer2_sec);
		chk(pages[i].condition.compare_operator);
		chk(pages[i].character_name);
		chk(pages[i].character_index);
		chk(pages[i].character_direction);
		chk(pages[i].character_pattern);
		chk(pages[i].translucent);
		chk(pages[i].move_type);
		chk(pages[i].move_frequency);
		chk(pages[i].trigger);
		chk(pages[i].layer);
		chk(pages[i].overlap_forbidden);
		chk(pages[i].animation_type);
		chk(pages[i].move_speed);
		chk(pages[i].move_route.repeat);
		chk(pages[i].move_route.skippable);
		chk(pages[i].move_route.move_commands.size());
		for (unsigned int j = 0; j < e1.pages[i].move_route.move_commands.size(); j++)
		{
			chk(pages[i].move_route.move_commands[j].command_id);
			chk(pages[i].move_route.move_commands[j].parameter_string);
			chk(pages[i].move_route.move_commands[j].parameter_a);
			chk(pages[i].move_route.move_commands[j].parameter_b);
			chk(pages[i].move_route.move_commands[j].parameter_c);
		}
		chk(pages[i].event_commands.size());
		for (unsigned int j = 0; j < e1.pages[i].event_commands.size(); j++)
		{
			chk(pages[i].event_commands[j].code);
			chk(pages[i].event_commands[j].indent);
			chk(pages[i].event_commands[j].string);
			chk(pages[i].event_commands[j].parameters.size());
			for (unsigned int k = 0; k < e1.pages[i].event_commands[j].parameters.size(); k++)
				chk(pages[i].event_commands[j].parameters[k]);
		}
	}
	return true;
#undef chk
}

lcf::rpg::Event EventDialog::getEvent() const
{
	switch(lst_result)
	{
	case (QDialogButtonBox::Apply):
		return a_event;
	case (QDialogButtonBox::Ok):
		return m_event;
	}
	return r_event;
}

void EventDialog::setEvent(lcf::rpg::Event& event)
{
	m_event = event;
	r_event = event;
	lst_result = QDialogButtonBox::Cancel;
	ui->lineName->setText(ToQString(m_event.name));
	this->setWindowTitle(QString("EV: %1").arg(m_event.ID));
	refreshEventPageTabs();
}

void EventDialog::apply()
{
	m_event.name = ToDBString(ui->lineName->text());
	a_event = m_event;
	if (equalEvents(a_event, r_event))
		lst_result = QDialogButtonBox::Cancel;
	else
		lst_result = QDialogButtonBox::Apply;
}

void EventDialog::ok()
{
	m_event.name = ToDBString(ui->lineName->text());
	if (equalEvents(m_event, r_event))
		lst_result = QDialogButtonBox::Cancel;
	else
		lst_result = QDialogButtonBox::Ok;
}

void EventDialog::selectPage(int page, int line)
{
	if (page > 0 && page <= ui->tabEventPages->count()) {
		ui->tabEventPages->setCurrentIndex(page - 1);
		if (line > 0) {
			static_cast<EventPageWidget*>(ui->tabEventPages->widget(page - 1))->selectCommand(line - 1);
		}
	}
}

namespace {
/** Puts its widgets in a row, going on in the next one when full */
class FlowLayout : public QLayout {
public:
	explicit FlowLayout(QWidget* parent) : QLayout(parent) {
		setContentsMargins(0, 0, 0, 0);
		setSpacing(2);
	}
	~FlowLayout() override {
		while (auto* item = takeAt(0)) {
			delete item;
		}
	}
	void addItem(QLayoutItem* item) override { m_items.push_back(item); }
	int count() const override { return static_cast<int>(m_items.size()); }
	QLayoutItem* itemAt(int index) const override {
		return index >= 0 && index < count() ? m_items[index] : nullptr;
	}
	QLayoutItem* takeAt(int index) override {
		if (index < 0 || index >= count()) {
			return nullptr;
		}
		auto* item = m_items[index];
		m_items.erase(m_items.begin() + index);
		return item;
	}
	Qt::Orientations expandingDirections() const override { return {}; }
	bool hasHeightForWidth() const override { return true; }
	int heightForWidth(int width) const override { return place(QRect(0, 0, width, 0), false); }
	QSize sizeHint() const override { return minimumSize(); }
	QSize minimumSize() const override {
		QSize size;
		for (auto* item : m_items) {
			size = size.expandedTo(item->minimumSize());
		}
		return size;
	}
	void setGeometry(const QRect& rect) override {
		QLayout::setGeometry(rect);
		place(rect, true);
	}

private:
	int place(const QRect& rect, bool move) const {
		int x = rect.x();
		int y = rect.y();
		int line = 0;
		for (auto* item : m_items) {
			const QSize size = item->sizeHint();
			if (x + size.width() > rect.right() + 1 && line > 0) {
				x = rect.x();
				y += line + spacing();
				line = 0;
			}
			if (move) {
				item->setGeometry(QRect(QPoint(x, y), size));
			}
			x += size.width() + spacing();
			line = std::max(line, size.height());
		}
		return y + line - rect.y();
	}

	std::vector<QLayoutItem*> m_items;
};
}

void EventDialog::setEmbedded()
{
	m_embedded = true;
	setWindowFlags(Qt::Widget);
	ui->buttonBox->hide();
	layout()->setContentsMargins(0, 0, 0, 0);
	// The page buttons fit a narrow panel
	for (auto* button : { ui->pushNewPage, ui->pushCopyPage, ui->pushPastePage, ui->pushDeletePage }) {
		button->setMinimumSize(0, 0);
		button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	}
	// The name gets the room the buttons leave
	ui->groupBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	ui->pushNewPage->setText(tr("New"));
	ui->pushCopyPage->setText(tr("Copy"));
	ui->pushPastePage->setText(tr("Paste"));
	ui->pushDeletePage->setText(tr("Delete"));
	ui->pushNewPage->setToolTip(tr("New Page"));
	ui->pushCopyPage->setToolTip(tr("Copy Page"));
	ui->pushPastePage->setToolTip(tr("Paste Page"));
	ui->pushDeletePage->setToolTip(tr("Delete Page"));
	for (auto* button : { ui->pushNewPage, ui->pushCopyPage, ui->pushPastePage, ui->pushDeletePage }) {
		button->setFixedWidth(button->fontMetrics().horizontalAdvance(button->text()) + 24);
	}

	// Tabs weigh too much in the panel: numbers to click, the pages without a frame
	ui->tabEventPages->tabBar()->hide();
	ui->tabEventPages->setDocumentMode(true);
	m_pageBar = new QWidget(this);
	new FlowLayout(m_pageBar);
	m_pageBar->setStyleSheet(
		"QToolButton { border: none; border-radius: 3px; padding: 2px 8px; }"
		"QToolButton:hover:!checked { background: palette(midlight); }"
		"QToolButton:checked { background: palette(highlight); color: palette(highlighted-text); }");
	m_pageButtons = new QButtonGroup(m_pageBar);
	connect(m_pageButtons, &QButtonGroup::idClicked, ui->tabEventPages, &QTabWidget::setCurrentIndex);
	connect(ui->tabEventPages, &QTabWidget::currentChanged, this, [this](int index) {
		if (auto* button = m_pageButtons->button(index)) {
			button->setChecked(true);
		}
	});
	auto* box = static_cast<QBoxLayout*>(layout());
	box->insertWidget(box->indexOf(ui->tabEventPages), m_pageBar);
	refreshPageBar();
}

void EventDialog::refreshPageBar()
{
	if (!m_pageBar) {
		return;
	}
	for (auto* button : m_pageButtons->buttons()) {
		m_pageButtons->removeButton(button);
		delete button;
	}
	delete m_pageBar->findChild<QLabel*>();
	auto* flow = m_pageBar->layout();
	auto* label = new QLabel(tr("Page"), m_pageBar);
	label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	label->setContentsMargins(0, 0, 6, 0);
	flow->addWidget(label);
	for (int i = 0; i < ui->tabEventPages->count(); ++i) {
		auto* button = new QToolButton(m_pageBar);
		button->setText(QString::number(i + 1));
		button->setCheckable(true);
		button->setCursor(Qt::PointingHandCursor);
		if (i < static_cast<int>(m_event.pages.size())) {
			button->setToolTip(EventPageWidget::summary(m_project, m_event.pages[i]));
		}
		m_pageButtons->addButton(button, i);
		flow->addWidget(button);
	}
	if (auto* button = m_pageButtons->button(ui->tabEventPages->currentIndex())) {
		button->setChecked(true);
	}
	// As tall as the numbers, the text in the middle
	if (auto* button = m_pageButtons->button(0)) {
		label->setFixedHeight(button->sizeHint().height());
	}
}

void EventDialog::setLocation(const QString& location, int map_id)
{
	m_location = location;
	m_map_id = map_id;
}

lcf::rpg::Event EventDialog::currentEvent() const
{
	lcf::rpg::Event current = m_event;
	current.name = ToDBString(ui->lineName->text());
	return current;
}

bool EventDialog::isModified() const
{
	const lcf::rpg::Event& saved = lst_result == QDialogButtonBox::Apply ? a_event : r_event;
	return !equalEvents(currentEvent(), saved);
}

void EventDialog::markApplied()
{
	r_event = currentEvent();
	lst_result = QDialogButtonBox::Cancel;
}

void EventDialog::resizeEvent(QResizeEvent* event)
{
	QDialog::resizeEvent(event);
	if (!m_embedded) {
		return;
	}
	const bool wide = m_wideLayout ? width() >= EventPageWidget::NarrowBelow : width() >= EventPageWidget::WideFrom;
	if (wide == m_wideLayout) {
		return;
	}
	m_wideLayout = wide;
	for (int i = 0; i < ui->tabEventPages->count(); ++i) {
		static_cast<EventPageWidget*>(ui->tabEventPages->widget(i))->setWideLayout(wide);
	}
}

void EventDialog::showEvent(QShowEvent* event)
{
	QDialog::showEvent(event);
	if (m_embedded || m_fitted) {
		return;
	}
	m_fitted = true;
	// Once laid out: as tall as the settings need, if the screen has room
	QTimer::singleShot(0, this, [this] {
		auto* page = static_cast<EventPageWidget*>(ui->tabEventPages->currentWidget());
		const int missing = page ? page->settingsHeightMissing() : 0;
		if (missing > 0) {
			const QRect screen = this->screen()->availableGeometry();
			const int height = std::min(this->height() + missing, screen.height() - (frameGeometry().height() - this->height()));
			resize(width(), height);
			move(x(), std::max(screen.top(), std::min(y(), screen.bottom() - frameGeometry().height())));
		}
	});
}

bool EventDialog::closeForNavigation()
{
	if (!isModified()) {
		// Keeps what was applied
		reject();
		return true;
	}

	QMessageBox box(QMessageBox::Question, tr("Event changes"),
		tr("%1 has changes. Apply them before leaving?").arg(windowTitle()),
		QMessageBox::Apply | QMessageBox::Discard | QMessageBox::Cancel, this);
	box.setDefaultButton(QMessageBox::Apply);
	switch (box.exec()) {
		case QMessageBox::Apply:
			ok();
			accept();
			return true;
		case QMessageBox::Discard:
			reject();
			return true;
		default:
			return false;
	}
}

void EventDialog::on_pushNewPage_clicked() {
	int cur_index = ui->tabEventPages->currentIndex();
	m_event.pages.insert(m_event.pages.begin() + cur_index + 1, lcf::rpg::EventPage());
	refreshEventPageTabs();
	ui->tabEventPages->setCurrentIndex(cur_index + 1);
}

void EventDialog::on_pushCopyPage_clicked() {
	event_page_clipboard = m_event.pages[ui->tabEventPages->currentIndex()];
	ui->pushPastePage->setEnabled(true);
}

void EventDialog::on_pushPastePage_clicked() {
	int cur_index = ui->tabEventPages->currentIndex();
	m_event.pages.insert(m_event.pages.begin() + cur_index + 1, event_page_clipboard);
	refreshEventPageTabs();
	ui->tabEventPages->setCurrentIndex(cur_index + 1);
}

void EventDialog::on_pushDeletePage_clicked() {
	int cur_index = ui->tabEventPages->currentIndex();
	m_event.pages.erase(m_event.pages.begin() + cur_index);
	refreshEventPageTabs();
	ui->tabEventPages->setCurrentIndex(std::max(0, cur_index - 1));
}

void EventDialog::refreshEventPageTabs() {
	// clear() keeps the pages alive; the panel reuses this dialog for every event
	while (ui->tabEventPages->count() > 0) {
		auto* page = ui->tabEventPages->widget(0);
		ui->tabEventPages->removeTab(0);
		delete page;
	}
	for (unsigned int i = 0; i < m_event.pages.size(); i++)
	{
		EventPageWidget *tab = new EventPageWidget(m_project, this);
		tab->setEventPage(&(m_event.pages[i]));
		if (!m_location.isEmpty()) {
			NavLocation origin;
			if (m_map_id > 0) {
				origin = { NavLocation::Kind::MapEvent, m_map_id, m_event.x, m_event.y, m_event.ID, static_cast<int>(i) + 1, 0 };
			}
			tab->setContext(tr("%1, page %2").arg(m_location).arg(i + 1), origin);
		}
		tab->setAdaptive();
		// The modal dialog has room for the settings beside the commands
		tab->setWideLayout(!m_embedded || m_wideLayout);
		ui->tabEventPages->addTab(tab,QString::number(i+1));
	}
	ui->pushDeletePage->setEnabled(m_event.pages.size() >= 2);
	refreshPageBar();
}
