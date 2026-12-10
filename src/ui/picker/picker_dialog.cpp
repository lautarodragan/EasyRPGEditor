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

#include "picker_dialog.h"
#include "ui_picker_dialog.h"
#include "model/project.h"
#include "common/image_loader.h"
#include "picker_child_widget.h"
#include <QStandardItemModel>
#include <QFont>
#include <QMap>
#include "core.h"
#include <QGraphicsScene>
#include <QAbstractButton>
#include <QDialogButtonBox>

PickerDialog::PickerDialog(ProjectData &project, FileFinder::FileType file_type, PickerChildWidget* wrappedWidget, QWidget *parent) :
		QDialog(parent),
		ui(new Ui::PickerDialog),
		m_project(project),
		m_file_type(file_type) {
	ui->setupUi(this);
	wrappedWidget->setParent(this);
	ui->wrappedWidget = wrappedWidget;
	ui->sidebar->insertWidget(1, wrappedWidget);

	ui->filesystemView->setRootIsDecorated(false);
	ui->filesystemView->setHeaderHidden(true);

	m_model = new QStandardItemModel(this);
	ui->filesystemView->setModel(m_model);
	ui->filesystemView->setEditTriggers(QAbstractItemView::NoEditTriggers);

	QObject::connect(ui->buttonBox, &QDialogButtonBox::clicked, this, &PickerDialog::buttonClicked);

	// Follows the keyboard too, not only clicks
	QObject::connect(ui->filesystemView->selectionModel(), &QItemSelectionModel::currentChanged, this, &PickerDialog::currentFileChanged);
	QObject::connect(ui->filesystemView, &QAbstractItemView::doubleClicked, this, [this] {
		ui->wrappedWidget->fileActivated();
	});

	if (file_type == FileFinder::FileType::Image) {
		ui->wrappedWidget->setView(ui->graphicsView);
		QObject::connect(ui->graphicsView, &RpgGraphicsViewBase::clicked, this, &PickerDialog::viewClicked);
	} else {
		ui->graphicsView->setVisible(false);
	}
}

PickerDialog::~PickerDialog() {
	delete ui;
}

void PickerDialog::buttonClicked(QAbstractButton* button) {
	switch (ui->buttonBox->standardButton(button)) {
		case QDialogButtonBox::Ok:
			emit fileSelected(m_currentFile.completeBaseName());
			QDialog::accept();
			break;
		case QDialogButtonBox::Cancel:
		case QDialogButtonBox::Close:
			QDialog::reject();
			break;
		case QDialogButtonBox::Apply:
			emit fileSelected(m_currentFile.completeBaseName());
			break;
		case QDialogButtonBox::Help:
			// TODO
			break;
		default:
			break;
	}
}

void PickerDialog::setNoneEntry(const QString& label) {
	m_noneLabel = label;
}

void PickerDialog::fillList(const QString& dir) {
	m_model->clear();
	const QStringList suffixes = FileFinder::GetFiltersForType(m_file_type);
	auto matches = [&](const QFileInfo& info) {
		if (m_file_type == FileFinder::FileType::Default)
			return true;
		return suffixes.contains("." + info.suffix().toLower());
	};

	// By name without extension, case insensitive, like the game looks them up
	QMap<QString, QStandardItem*> items;
	auto add = [&](const QString& path, bool rtp) {
		if (path.isEmpty())
			return;
		for (const QFileInfo& info : QDir(path).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase)) {
			const QString key = info.completeBaseName().toLower();
			if (!matches(info) || items.contains(key))
				continue;
			auto* item = new QStandardItem(info.completeBaseName());
			item->setData(info.absoluteFilePath(), Qt::UserRole);
			if (rtp) {
				QFont font = item->font();
				font.setItalic(true);
				item->setFont(font);
				item->setToolTip(tr("From the RTP"));
			}
			items.insert(key, item);
		}
	};
	add(m_project.project().findDirectory(dir), false);
	if (!core().rtpPath("").isEmpty())
		add(FileFinder::Find(QDir(core().rtpPath("")), dir, FileFinder::FileType::Default, QDir::Dirs), true);

	if (!m_noneLabel.isEmpty()) {
		auto* none = new QStandardItem(m_noneLabel);
		none->setData(QString(), Qt::UserRole);
		m_model->appendRow(none);
	}
	for (auto* item : items)
		m_model->appendRow(item);
}

void PickerDialog::showFile(const QString& path) {
	m_currentFile = path.isEmpty() ? QFileInfo() : QFileInfo(path);
	ui->wrappedWidget->fileChanged(path.isEmpty() ? QString() : m_currentFile.absoluteFilePath());
	if (m_file_type == FileFinder::FileType::Image) {
		QPixmap image = path.isEmpty() ? QPixmap() : ImageLoader::Load(m_currentFile.absoluteFilePath());
		ui->wrappedWidget->imageChanged(image);
	}
}

void PickerDialog::setDirectoryAndFile(const QString &dir, const QString& initialFile) {
	m_dir.setPath(dir);
	fillList(dir);

	// The project's file, else the RTP's, else the none entry
	QModelIndex index;
	for (int row = 0; row < m_model->rowCount(); ++row) {
		QStandardItem* item = m_model->item(row);
		const bool none = item->data(Qt::UserRole).toString().isEmpty();
		if ((none && initialFile.isEmpty()) || (!none && item->text().compare(initialFile, Qt::CaseInsensitive) == 0)) {
			index = item->index();
			break;
		}
	}
	if (index.isValid()) {
		ui->filesystemView->setCurrentIndex(index);
		ui->filesystemView->scrollTo(index);
	}
	showFile(index.isValid() ? index.data(Qt::UserRole).toString() : QString());
}

void PickerDialog::setBrowseOnly() {
	ui->buttonBox->setStandardButtons(QDialogButtonBox::Close);
}

void PickerDialog::currentFileChanged(const QModelIndex &index) {
	showFile(index.data(Qt::UserRole).toString());
}

void PickerDialog::viewClicked(const QPointF& pos) {
	ui->wrappedWidget->clicked(pos);
}
