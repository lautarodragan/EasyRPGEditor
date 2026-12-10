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

#include <QDialog>
#include <QDir>
#include <QMouseEvent>

#include "common/filefinder.h"

class ProjectData;
class QStandardItemModel;
class QAbstractButton;
class PickerChildWidget;

namespace Ui {
class PickerDialog;
}

class PickerDialog : public QDialog {
	Q_OBJECT

public:
	explicit PickerDialog(ProjectData& project, FileFinder::FileType file_type = FileFinder::FileType::Default, PickerChildWidget* wrappedWidget = nullptr, QWidget *parent = nullptr);
	~PickerDialog() override;

	void setDirectoryAndFile(const QString& dir, const QString& initialFile);

	/** Only browse files, with a single Close button */
	void setBrowseOnly();

	/**
	 * Adds an entry without a file at the top of the list, selected when the
	 * initial file is empty. Choosing it emits fileSelected with an empty name.
	 * Call before setDirectoryAndFile.
	 */
	void setNoneEntry(const QString& label);

signals:
	void fileSelected(QString baseName);

private slots:
	void currentFileChanged(const QModelIndex &index);
	void buttonClicked(QAbstractButton* button);
	void viewClicked(const QPointF& pos);

protected:
	Ui::PickerDialog *ui;

private:
	/** Lists the files of dir in the project and then the ones of the RTP that the project lacks */
	void fillList(const QString& dir);
	void showFile(const QString& path);

	ProjectData& m_project;
	QDir m_dir;
	QFileInfo m_currentFile;
	QStandardItemModel* m_model = nullptr;
	QString m_noneLabel;
	FileFinder::FileType m_file_type;
};
