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

#include "ui/other/new_project_dialog.h"
#include "ui/other/open_project_dialog.h"
#include "ui/other/import_project_dialog.h"
#include "ui/other/rtp_path_dialog.h"
#include "ui/event/event_dialog.h"
#include "ui/maptree/map_properties_dialog.h"
#include "main_window.h"
#include "ui_main_window.h"
#include "common/dbstring.h"
#include "version.h"
#include "ui/picker/picker_audio_widget.h"
#include "ui/picker/picker_dialog.h"
#include <lcf/rpg/music.h>
#include <QImage>
#include <QToolBar>
#include <QTreeWidgetItemIterator>
#include <QAction>
#include <QShortcut>
#include <QMenu>
#include <QCloseEvent>
#include <QApplication>
#include <QDockWidget>
#include <QLabel>
#include <QStackedWidget>
#include "ui/map/events_panel.h"
#include <QFileInfo>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <QScrollBar>
#include <QStringList>
#include <QDir>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <cassert>
#include <sstream>
#include <iomanip>
#include "core.h"
#include <lcf/lmu/reader.h>
#include <lcf/lmt/reader.h>
#include <lcf/ldb/reader.h>
#include <lcf/inireader.h>
#include <lcf/rpg/map.h>
#include <lcf/rpg/mapinfo.h>
#include "model/project.h"
#include "qmlbinding/project_data_gadget.h"

Q_DECLARE_METATYPE(QList<int>)
Q_DECLARE_METATYPE(QList<float>)

const std::vector<QString> resource_dirs =
	{BACKDROP, BATTLE, BATTLE2, BATTLECHARSET, BATTLEWEAPON, CHARSET, CHIPSET, FACESET,
	GAMEOVER, MONSTER, MOVIE, MUSIC, PANORAMA, PICTURE, SOUND, SYSTEM, SYSTEM2, TITLE};

static void recurseAddDir(QDir d, QStringList & list) {

	QStringList qsl = d.entryList(QDir::NoDotAndDotDot | QDir::Dirs | QDir::Files);

	foreach (QString file, qsl) {

		QFileInfo finfo(QString("%1/%2").arg(d.path()).arg(file));

		if (finfo.isSymLink())
			return;

		if (finfo.isDir()) {

			QString dirname = finfo.fileName();
			QDir sd(finfo.filePath());

			recurseAddDir(sd, list);

		} else
			list << QDir::toNativeSeparators(finfo.filePath());
	}
}

#ifdef Q_OS_WIN
static void associateFileTypes(const QStringList &fileTypes)
{
	QString displayName = QGuiApplication::applicationDisplayName();
	QString filePath = QCoreApplication::applicationFilePath();
	QString fileName = QFileInfo(filePath).fileName();

	QSettings settings("HKEY_CURRENT_USER\\Software\\Classes\\Applications\\" + fileName, QSettings::NativeFormat);
	settings.setValue("FriendlyAppName", displayName);

	settings.beginGroup("SupportedTypes");
	foreach (const QString& fileType, fileTypes)
		settings.setValue(fileType, QString());
	settings.endGroup();

	settings.beginGroup("shell");
	settings.beginGroup("open");
	settings.setValue("FriendlyAppName", displayName);
	settings.beginGroup("Command");
	settings.setValue(".", QChar('"') + QDir::toNativeSeparators(filePath) + QString("\" \"%1\""));
}
//! [0]
#endif




namespace {
	MainWindow* s_instance = nullptr;
}

MainWindow::MainWindow(QWidget *parent) :
	QMainWindow(parent),
	ui(new Ui::MainWindow)
{
	s_instance = this;
	ui->setupUi(this);
	refreshIcons();

	// Hide map ids
	ui->treeMap->hideColumn(1);
	// Created hardcoded toolbar for palette window.
	ui->widgetBar->layout()->addWidget(ui->toolBar);
	ui->widgetBar2->layout()->addWidget(ui->toolBar2);
	setupMapFilter();
	setupMapTreeMenu();
	setupNavigation();
	setupEventsPanel();
	setupSearchPanel();
	setupPanelShortcuts();
	//Create dialogs
	dlg_resource = new ResourceManagerDialog(this);
	dlg_resource->setModal(true);
	dlg_db = nullptr;
	m_paletteScene = new PaletteScene(ui->graphicsPalette);
	ui->graphicsPalette->setScene(m_paletteScene);
	ui->graphicsPalette->verticalScrollBar()->setSliderPosition(1);
	connect(&core(),
			SIGNAL(toolChanged()),
			this,
			SLOT(updateToolActions()));
	connect(&core(),
			SIGNAL(layerChanged()),
			this,
			SLOT(updateLayerActions()));
	connect(&core(),
			SIGNAL(layerChanged()),
			m_paletteScene,
			SLOT(onLayerChange()));
	connect(&core(),
			SIGNAL(chipsetChanged()),
			m_paletteScene,
			SLOT(onChipsetChange()));
	update_actions();
	core().setRtpDir(m_settings.value(RTP_KEY, QString()).toString());
	if (core().rtpPath("").isEmpty())
		on_actionDebugRtpPath_triggered();
	core().setDefDir(m_settings.value(DEFAULT_DIR_KEY,
										qApp->applicationDirPath()).toString());
	updateLayerActions();
	updateToolActions();
}

MainWindow::~MainWindow()
{
	s_instance = nullptr;
	delete ui;
	delete searchdialog;
	delete dlg_resource;
	delete dlg_db;
}

void MainWindow::LoadLastProject()
{
	QString l_project = m_settings.value(CURRENT_PROJECT_KEY, QString()).toString();
	if (!l_project.isEmpty())
		LoadProject(l_project);
}

void MainWindow::LoadProject(QString foldername)
{
	auto prj = Project::load(foldername);

	if (!prj) {
		QMessageBox::critical(this,
							  tr("Error loading project"),
							  QString(tr("Failed to load project %1")).arg(foldername));
		return;
	}

	if (!prj->loadDatabaseAndMapTree()) {
		QMessageBox::critical(this,
							  tr("Error loading project"),
							  QString(tr("Failed to load database or maptree of %1")).arg(foldername));
		return;
	}

	core().project() = prj;

	delete searchdialog;
	searchdialog = new SearchDialog(core().project()->projectData(), *this, m_searchDock, true);
	m_searchDock->setWidget(searchdialog);

	//m_projSett = new QSettings(core().project()->findFile(ROOT, EASY_CFG), QSettings::IniFormat, this);
	//QString title = m_projSett->value(GAMETITLE, tr("Untitled")).toString();
	setWindowTitle(tr("EasyRPG Editor") + " - " +  core().project()->gameTitle());
	//core().setLayer(static_cast<Core::Layer>(m_projSett->value(LAYER, Core::LOWER).toInt()));
	//core().setTileSize(m_projSett->value(TILESIZE, 16).toInt());
	//QList<QVariant> m_mapList = m_projSett->value(MAPS, QList<QVariant>()).toList();
	//QList<QVariant> m_scaleList = m_projSett->value(SCALES, QList<QVariant>()).toList();
	m_settings.setValue(CURRENT_PROJECT_KEY, core().project()->projectDir().absolutePath());
	m_mapFilter->clear();
	ui->treeMap->clear();
	m_back.clear();
	m_forward.clear();
	updateNavigationActions();
	QTreeWidgetItem *root = new QTreeWidgetItem();
	root->setData(1, Qt::DisplayRole, 0);
	root->setData(0,Qt::DisplayRole,  core().project()->gameTitle());
	updateTreeIcon(root);
	lcf::rpg::TreeMap maps = core().project()->treeMap();
	ui->treeMap->addTopLevelItem(root);
	m_treeItems.clear();
	m_treeItems[0] = root;
	//Add Items
	for (unsigned int i = 1; i < maps.maps.size(); i++)
	{
		QTreeWidgetItem *item = new QTreeWidgetItem();
		item->setData(1,Qt::DisplayRole,maps.maps[i].ID);
		item->setData(0,Qt::DisplayRole,ToQString(maps.maps[i].name));
		updateTreeIcon(item);
		m_treeItems[maps.maps[i].ID] = item;
	}
	//Parent Items
	for (unsigned int i = 1; i < (maps.tree_order.size()); i++)
	{
		int id = maps.tree_order[i];
		lcf::rpg::MapInfo info;
		for (unsigned int j = 0; j < maps.maps.size(); j++)
			if (id == maps.maps[j].ID)
			{
				info = maps.maps[j];
				break;
			}
		m_treeItems[info.parent_map]->addChild(m_treeItems[info.ID]);
		if (info.ID == maps.active_node)
		{
			ui->treeMap->setCurrentItem(m_treeItems[info.ID]);
			this->on_treeMap_itemDoubleClicked(m_treeItems[info.ID], 0);
		}
	}
	//Expand Items
	for (unsigned int i = 0; i < maps.maps.size(); i++)
	{
		m_treeItems[maps.maps[i].ID]->setExpanded(maps.maps[i].expanded_node);
	}

	/*for(int i = 0; i < m_mapList.count(); i++)
	{
		int mapId = m_mapList[i].toInt();
		if (mapId == 0)
			continue;

		QGraphicsView *view = getView(mapId);
		MapScene *scene = getScene(mapId);
		scene->setScale(i < m_scaleList.size() ? m_scaleList[i].toFloat() : 1.0);
		ui->tabMap->setCurrentWidget(view);
	}*/
	update_actions();
}

void MainWindow::ImportProject(const QDir& src_dir, QDir& target_dir, bool convert_xyz)
{
	if (!FileFinder::IsRPG2kProject(src_dir)) {
		QMessageBox::critical(this,
			tr("Error loading project"),
			QString(tr("The selected project %1 is not a legacy RPG Maker project")).arg(src_dir.dirName()));
		return;
	}

	auto prj = Project::load(src_dir);

	if (!prj) {
		QMessageBox::critical(this,
							  tr("Error loading project"),
							  QString(tr("Failed to load project %1")).arg(src_dir.dirName()));
		return;
	}

	if (!prj->loadDatabaseAndMapTree()) {
		QMessageBox::critical(this,
							  tr("Error loading project"),
							  QString(tr("Failed to load database or maptree of %1")).arg(src_dir.dirName()));
		return;
	}

	// Load all maps
	lcf::rpg::TreeMap& maps = prj->treeMap();
	QProgressDialog progress(tr("Processing Maps..."), "", 0, 0, this);
	progress.setMaximum(static_cast<int>(maps.maps.size()));
	progress.setWindowModality(Qt::WindowModal);

	std::vector<std::tuple<int, std::unique_ptr<lcf::rpg::Map>>> loaded_maps;

	for (size_t i = 1; i < maps.maps.size(); i++) {
		progress.setValue(static_cast<int>(i));
		if (maps.maps[i].type == lcf::rpg::TreeMap::MapType_area)
			continue;
		loaded_maps.push_back(std::make_tuple(maps.maps[i].ID, prj->loadMap(maps.maps[i].ID)));
	}

	// Save new database and treemap
	prj->relocate(target_dir, FileFinder::ProjectType::EasyRpg);
	progress.setLabelText(tr("Importing database and map tree..."));
	progress.setValue(0);
	progress.setMaximum(0);
	prj->saveDatabase(false);
	prj->saveTreeMap();

	progress.setLabelText(tr("Importing maps..."));
	progress.setMaximum(static_cast<int>(loaded_maps.size()));
	int i = 1;
	for (auto& [id, map] : loaded_maps) {
		prj->saveMap(*map, id, false);
		progress.setValue(i++);
	}
	loaded_maps.clear();

	progress.setLabelText(tr("Importing resources..."));

	// Create all asset directories
	for (const QString& dir : resource_dirs)
		target_dir.mkpath(dir);

	QStringList entries;
	for (const QString& dir : resource_dirs) {
		// Enumerate source files
		QDir subdir = src_dir;
		if (subdir.cd(dir)) {
			recurseAddDir(subdir, entries);
		}
	}

	progress.setMaximum(entries.count());

	// Copy all assets from the asset subdirectories
	for (int i = 0; i < entries.count(); i++) {
		progress.setValue(i);
		QFileInfo info(entries[i]);
		QString dest_file = target_dir.path() + "/" + info.dir().dirName() + "/" + info.fileName();
		if (!QFile::copy(entries[i], dest_file))
		{
			QMessageBox box(this);
			QString name = tr("Error");
			QString text = tr("Could not copy file %1 to \n"
							  "%2").arg(entries[i]).arg(dest_file);

			box.setModal(true);
			box.setWindowTitle(name);
			box.setText(QString::fromLatin1("%1").arg(text));
			box.setIcon(QMessageBox::Critical);
			box.setStandardButtons(QMessageBox::Ok);

			box.exec();

			on_actionProjectClose_triggered();
			return;
		}
		if (convert_xyz && info.dir().dirName() != MUSIC && info.dir().dirName() != SOUND)
		{
			QFile file(dest_file);
			bool success = file.open(QIODevice::ReadOnly);
			if (success && file.read(4) == "XYZ1")
			{
				QString conv_path = target_dir.path() + "/" + info.dir().dirName() + "/" + info.completeBaseName() + ".png";
				if (convertXYZtoPNG(file, conv_path))
					file.remove();
				else
					qWarning() << QString(tr("Failed to convert %1 to PNG")).arg(dest_file);
			}
		}

	}
	progress.setValue(entries.count());

	QList<QVariant> m_mapList;
	QList<QVariant> m_scaleList;
	m_mapFilter->clear();
	ui->treeMap->clear();
	m_back.clear();
	m_forward.clear();
	updateNavigationActions();
	QTreeWidgetItem *root = new QTreeWidgetItem();
	root->setData(1, Qt::DisplayRole, 0);
	root->setData(0,Qt::DisplayRole,  prj->gameTitle());
	updateTreeIcon(root);
	ui->treeMap->addTopLevelItem(root);
	m_treeItems.clear();
	m_treeItems[0] = root;
	core().project() = prj;

	//Add Items
	for (unsigned int i = 1; i < maps.maps.size(); i++)
	{
		QTreeWidgetItem *item = new QTreeWidgetItem();
		item->setData(1,Qt::DisplayRole,maps.maps[i].ID);
		item->setData(0,Qt::DisplayRole,ToQString(maps.maps[i].name));
		updateTreeIcon(item);
		m_treeItems[maps.maps[i].ID] = item;
	}
	//Parent Items
	for (unsigned int i = 0; i < maps.maps.size(); i++)
	{
		int id = maps.tree_order[i];
		lcf::rpg::MapInfo info;
		for (unsigned int j = 0; j < maps.maps.size(); j++)
			if (id == maps.maps[j].ID)
			{
				info = maps.maps[j];
				break;
			}
		m_treeItems[info.parent_map]->addChild(m_treeItems[info.ID]);
		if (info.ID == maps.active_node)
		{
			ui->treeMap->setCurrentItem(m_treeItems[info.ID]);
			m_mapList.push_back(info.ID);
			m_scaleList.push_back(1.0);
		}
	}
	//Expand Items
	for (unsigned int i = 0; i < maps.maps.size(); i++)
	{
		m_treeItems[maps.maps[i].ID]->setExpanded(maps.maps[i].expanded_node);
	}

	/*m_projSett = new QSettings(core().project()->findFile(ROOT, EASY_CFG),
							   QSettings::IniFormat,
							   this);
	m_projSett->setValue(GAMETITLE, title);
	m_projSett->setValue(LAYER, core().layer());
	m_projSett->setValue(MAPS, m_mapList);
	m_projSett->setValue(SCALES, m_scaleList);
	m_projSett->setValue(TILESIZE, 16);
	this->on_treeMap_itemDoubleClicked(m_treeItems[m_mapList[0].toInt()], 0);*/

	setWindowTitle(tr("EasyRPG Editor") + " - " +  core().project()->gameTitle());
	m_settings.setValue(CURRENT_PROJECT_KEY, core().project()->projectDir().absolutePath());
}

bool MainWindow::convertXYZtoPNG(QFile &xyz_file, QString out_path)
{
	QByteArray compressed_data(xyz_file.readAll());
	assert(!compressed_data.isEmpty());
	uint16_t width = static_cast<uint16_t>(static_cast<uint8_t>(compressed_data[0]) + (static_cast<uint8_t>(compressed_data[1]) << 8));
	uint16_t height = static_cast<uint16_t>(static_cast<uint8_t>(compressed_data[2]) + (static_cast<uint8_t>(compressed_data[3]) << 8));
	uint32_t size = width * height;
	// Put the total size in the first 4 bytes to make it valid for qUncompress
	for (int i = 0; i < 4; ++i)
		compressed_data[i] = static_cast<char>((reinterpret_cast<uint8_t*>(&size))[3-i]);

	QByteArray xyz_data(qUncompress(compressed_data));

	if (xyz_data.isEmpty())
		return false;

	QImage image(reinterpret_cast<uchar*>(xyz_data.data()) + 768, width, height, QImage::Format_Indexed8);
	// Add color table
	for (int i = 0; i < 256; ++i)
		image.setColor(i, qRgb(xyz_data[i * 3], xyz_data[i * 3 + 1], xyz_data[i * 3 + 2]));

	return image.save(out_path, "PNG");
}

void MainWindow::on_actionQuit_triggered()
{
	if (saveAll()) {
		//this->on_actionJukebox_triggered(true);
		qApp->quit();
	}
}

void MainWindow::on_actionPaletteToggle_triggered(bool checked)
{
	if (checked)
		ui->dockPalette->show();
	else
		ui->dockPalette->hide();
}

void MainWindow::on_actionMapTreeToggle_triggered(bool checked)
{
	if (checked)
		ui->dockMapTree->show();
	else
		ui->dockMapTree->hide();
}

void MainWindow::on_actionResourceManager_triggered()
{
	dlg_resource->show();
}

void MainWindow::on_actionDatabase_triggered()
{
	execDatabase({});
}

void MainWindow::execDatabase(const std::function<void(DatabaseDialog&)>& setup)
{
	if (dlg_db)
		delete dlg_db;
	dlg_db = new DatabaseDialog(core().project()->projectData(), this);
	dlg_db->setModal(true);
	if (setup) {
		setup(*dlg_db);
	}
	dlg_db->exec();
}

void MainWindow::on_actionDatabaseNew_triggered() {
	auto engine = core().qmlEngine();

	// Inject ProjectData into the QML
	auto* projectGadget = engine->singletonInstance<ProjectDataGadget*>(
		"org.easyrpg.editor", "ProjectData"
	);

	projectGadget->setProjectData(&core().project()->projectData());

	engine->loadFromModule("org.easyrpg.editor", "DatabaseWindow");

	if (engine->rootObjects().isEmpty()) {
		 return;
	}
}

void MainWindow::update_actions()
{
	bool has_project = core().project() != nullptr;

	ui->actionDrawCircle->setEnabled(has_project);
	ui->actionGameDiskCreate->setEnabled(has_project);
	ui->actionDatabase->setEnabled(has_project);
	ui->actionDatabaseNew->setEnabled(has_project);
	ui->actionDrawPen->setEnabled(has_project);
	ui->actionDrawFill->setEnabled(has_project);
	ui->actionProjectImport->setEnabled(!has_project);
	ui->actionDrawRectangle->setEnabled(has_project);
	ui->actionResourceManager->setEnabled(has_project);
	ui->actionJukebox->setEnabled(has_project);
	ui->actionZoom100->setEnabled(has_project);
	ui->actionMapRevert->setEnabled(currentScene() && currentScene()->isModified());
	ui->actionZoomIn->setEnabled(has_project);
	ui->actionZoomOut->setEnabled(has_project);
	ui->actionSearch->setEnabled(has_project);
	ui->actionUndo->setEnabled(currentScene() && currentScene()->isModified());
	ui->actionZoom->setEnabled(has_project);
	ui->actionProjectClose->setEnabled(has_project);
	ui->actionLayerEvents->setEnabled(has_project);
	ui->actionFullScreenToggle->setEnabled(has_project);
	ui->actionLayerLower->setEnabled(has_project);
	ui->actionLayerUpper->setEnabled(has_project);
	ui->actionProjectNew->setEnabled(!has_project);
	ui->actionProjectOpen->setEnabled(!has_project);
	ui->actionPlayTest->setEnabled(has_project);
	ui->actionMapSave->setEnabled(currentScene() && currentScene()->isModified());
	ui->actionScriptEditor->setEnabled(has_project);
	ui->actionTitleBackgroundToggle->setEnabled(has_project);
	ui->actionMapNew->setEnabled(has_project);
	ui->actionMapProperties->setEnabled(has_project);
	ui->actionMapCopy->setEnabled(has_project);
	ui->actionMapPaste->setEnabled(has_project);
	ui->actionMapDelete->setEnabled(has_project);

	ui->actionMapProperties->setEnabled(ui->tabMap->count());
	ui->actionMapClose->setEnabled(ui->tabMap->count());
	ui->actionMapCopy->setEnabled(ui->treeMap->currentItem() && ui->treeMap->currentItem()->data(1,Qt::DisplayRole).toInt() != 0);
	ui->actionMapPaste->setEnabled(!m_copiedMap.isEmpty());
	ui->actionMapDelete->setEnabled(ui->treeMap->currentItem() && ui->treeMap->currentItem()->data(1,Qt::DisplayRole).toInt() != 0);
}

void MainWindow::on_actionProjectNew_triggered() {
	NewProjectDialog dlg(this);
	dlg.setDefDir(core().defDir());
	dlg.exec();
	if (dlg.result() == QDialog::Accepted)
	{
		if (dlg.getProjectFolder() == QString())
			return;
		QDir d_gamepath(core().defDir()+dlg.getProjectFolder());
		if (d_gamepath.exists())
		{
			int response = QMessageBox::warning(this,
							tr("Game folder exist"),
							QString(tr("The folder %1 where you want to place your new game already exist.\n"
									"Do you want to delete this folder and all it's content?")
									).arg(core().defDir()+dlg.getProjectFolder()),
							QMessageBox::Ok,
							QMessageBox::Cancel);
			if (response == QMessageBox::Cancel)
				return;
			removeDir(core().defDir()+dlg.getProjectFolder(),
					  core().defDir()+dlg.getProjectFolder());
		}
		else
			d_gamepath.mkpath(".");
		core().setTileSize(dlg.getTileSize());
		core().setDefDir(dlg.getDefDir());
		for (const QString& dir : resource_dirs)
			d_gamepath.mkpath(dir);
		m_settings.setValue(DEFAULT_DIR_KEY,dlg.getDefDir());

		QString t_folder = qApp->applicationDirPath()+"/templates/";

		if (!(QFile::copy(t_folder+EASY_DB, d_gamepath.absolutePath() + "/" + EASY_DB) &&
			QFile::copy(t_folder+EASY_MT, d_gamepath.absolutePath() + "/" + EASY_MT) &&
			QFile::copy(t_folder+"Map0001.emu", d_gamepath.absolutePath() + "/Map0001.emu"))) {
			QMessageBox::critical(this,
				tr("Creating new project failed"),
				tr("Copying of template failed"));
			return;
		}

		// Player not error checked because is not bundled
		QFile::copy(t_folder+PLAYER, d_gamepath.absolutePath() + "/" + PLAYER);

		auto prj = Project::load(d_gamepath);
		prj->loadDatabaseAndMapTree();
		core().project() = prj;

		core().project()->setGameTitle(dlg.getGameTitle());
		setWindowTitle(tr("EasyRPG Editor") + " - " +  core().project()->gameTitle());
		m_settings.setValue(CURRENT_PROJECT_KEY, core().project()->gameTitle());
		m_settings.setValue(CURRENT_PROJECT_KEY, core().project()->projectDir().absolutePath());

		/* Map tree */
		core().project()->treeMap().maps[0].name = ToDBString(core().project()->gameTitle());
		core().project()->saveTreeMap();

		/*m_projSett = new QSettings(core().project()->findFile(ROOT, EASY_CFG),
								   QSettings::IniFormat,
								   this);*/
		QList<QVariant> mapList;
		mapList.append(1);
		QList<QVariant> scaleList;
		scaleList.append(1.0);
		/*m_projSett->setValue(GAMETITLE, core().project()->gameTitle());
		m_projSett->setValue(LAYER, core().layer());
		m_projSett->setValue(MAPS, mapList);
		m_projSett->setValue(SCALES, scaleList);
		m_projSett->setValue(TILESIZE, 16);*/
		QTreeWidgetItem *root = new QTreeWidgetItem();
		root->setData(1, Qt::DisplayRole, 0);
		root->setData(0,Qt::DisplayRole,  core().project()->gameTitle());
		updateTreeIcon(root);
		lcf::rpg::TreeMap maps = core().project()->treeMap();
		ui->treeMap->addTopLevelItem(root);
		m_treeItems.clear();
		m_treeItems[0] = root;
		//Add Items
		for (unsigned int i = 1; i < maps.maps.size(); i++)
		{
			QTreeWidgetItem *item = new QTreeWidgetItem();
			item->setData(1,Qt::DisplayRole,maps.maps[i].ID);
			item->setData(0,Qt::DisplayRole,ToQString(maps.maps[i].name));
			updateTreeIcon(item);
			m_treeItems[maps.maps[i].ID] = item;
		}
		//Parent Items
		for (unsigned int i = 0; i < maps.maps.size(); i++)
		{
			int id = maps.tree_order[i];
			lcf::rpg::MapInfo info;
			for (unsigned int j = 1; j < maps.maps.size(); j++)
				if (id == maps.maps[j].ID)
				{
					info = maps.maps[j];
					break;
				}
			m_treeItems[info.parent_map]->addChild(m_treeItems[info.ID]);
			if (info.ID == maps.active_node)
			{
				ui->treeMap->setCurrentItem(m_treeItems[info.ID]);
			}
		}
		//Expand Items
		for (unsigned int i = 0; i < maps.maps.size(); i++)
		{
			m_treeItems[maps.maps[i].ID]->setExpanded(maps.maps[i].expanded_node);
		}
		QGraphicsView *view = getView(1);
		MapScene *scene = getScene(1);
		scene->setScale(0 < scaleList.size() ? scaleList[0].toFloat() : 1.0);
		ui->tabMap->setCurrentWidget(view);
		update_actions();

	}
}

bool MainWindow::removeDir(const QString & dirName, const QString &root)
{
	bool result = true;
	QDir dir(dirName);

	if (dir.exists(dirName)) {
		Q_FOREACH(QFileInfo info, dir.entryInfoList(QDir::NoDotAndDotDot | QDir::System | QDir::Hidden	| QDir::AllDirs | QDir::Files, QDir::DirsFirst))
		{
			if (info.isDir())
				result = removeDir(info.absoluteFilePath(),root);
			else
				result = QFile::remove(info.absoluteFilePath());

			if (!result)
			{
				QMessageBox::warning(this,
									 tr("An error ocurred"),
									 QString(tr("Could't delete %1")).arg(info.absoluteFilePath()),
									 QMessageBox::Ok);
				return false;
			}
		}
		if (root != dirName)
			result = dir.rmdir(dirName);
	}
	return result;
}

QGraphicsView *MainWindow::getView(int id)
{
	QGraphicsView* view = m_views[id];
	if (!view)
	{
		view = new QGraphicsView(this);
		m_views[id] = view;
		view->setTransformationAnchor(QGraphicsView::NoAnchor);
		QString mapName;
		for (auto & map : core().project()->treeMap().maps) {
			if (map.ID == id) {
				mapName = ToQString(map.name);
				break;
			}
		}
		ui->tabMap->addTab(view, themeIcon("map"), mapName);
		auto* scene = new MapScene(core().project()->projectData(), id, view, this);
		view->setScene(scene);
		auto* panel = new EventsPanel(core().project()->projectData(), *scene, m_eventsStack);
		m_eventsStack->addWidget(panel);
		m_eventPanels[id] = panel;
		// The first tab is current before its panel exists
		if (ui->tabMap->currentWidget() == view) {
			m_eventsStack->setCurrentWidget(panel);
		}
		connect(getScene(id),
				SIGNAL(mapChanged()),
				this,
				SLOT(on_mapChanged()));
		connect(getScene(id),
				SIGNAL(mapReverted()),
				this,
				SLOT(on_mapUnchanged()));
		connect(getScene(id),
				SIGNAL(mapSaved()),
				this,
				SLOT(on_mapUnchanged()));
		core().setCurrentMapEvents(getScene(id)->mapEvents());
		core().setCurrentMapId(id);
		getScene(id)->setScale(2.0);
		getScene(id)->Init();
	}
	return view;
}

MapScene *MainWindow::getScene(int id)
{
	QGraphicsView* view = m_views[id];
	if (!view)
		return nullptr;
	return (static_cast<MapScene*>(view->scene()));
}

QGraphicsView *MainWindow::getTabView(int index)
{
	if (index == -1)
		return nullptr;
	return (static_cast<QGraphicsView*>(ui->tabMap->widget(index)));
}

MapScene *MainWindow::getTabScene(int index)
{
	if (!getTabView(index))
		return nullptr;
	QGraphicsView* view = getTabView(index);
	return (static_cast<MapScene*>(view->scene()));
}

MapScene *MainWindow::currentScene()
{
	QGraphicsView* view = static_cast<QGraphicsView*>(ui->tabMap->currentWidget());
	if (!view)
		return nullptr;
	return (static_cast<MapScene*>(view->scene()));
}

void MainWindow::removeView(int id)
{
	QGraphicsView* view = m_views[id];
	MapScene* scene = static_cast<MapScene*>(view->scene());
	// The panel goes first, it refers to the scene
	delete m_eventPanels.take(id);
	m_views.remove(id);
	delete scene;
	delete view;
}

void MainWindow::updateLayerActions()
{
	ui->actionLayerLower->setChecked(core().layer() == Core::LOWER);
	ui->actionLayerUpper->setChecked(core().layer() == Core::UPPER);
	ui->actionLayerEvents->setChecked(core().layer() == Core::EVENT);
}

void MainWindow::updateToolActions()
{
	ui->actionZoom->setChecked(core().tool() == Core::ZOOM);
	ui->actionDrawPen->setChecked(core().tool() == Core::PENCIL);
	ui->actionDrawRectangle->setChecked(core().tool() == Core::RECTANGLE);
	ui->actionDrawCircle->setChecked(core().tool() == Core::CIRCLE);
	ui->actionDrawFill->setChecked(core().tool() == Core::FILL);
}

void MainWindow::on_actionProjectClose_triggered()
{
	m_settings.setValue(CURRENT_PROJECT_KEY, QString());
	int result = saveAll();

	if (result == true) {
		m_mapFilter->clear();
		ui->treeMap->clear();
		m_back.clear();
		m_forward.clear();
		updateNavigationActions();
		while (ui->tabMap->currentIndex() != -1)
			removeView(currentScene()->id());

		// The Jukebox refers to the project
		if (m_jukebox)
			m_jukebox->close();

		core().project().reset();

		m_copiedMap.clear();

		update_actions();
		setWindowTitle(tr("EasyRPG Editor"));
	}
}

void MainWindow::on_actionProjectOpen_triggered()
{
	OpenProjectDialog dlg(this);
	dlg.setDefaultDir(core().defDir());
	if (dlg.exec() == QDialog::Accepted)
		LoadProject(dlg.getProject()->projectDir().absolutePath());
	core().setDefDir(dlg.getDefaultDir());
	m_settings.setValue(DEFAULT_DIR_KEY,dlg.getDefaultDir());
}

void MainWindow::on_actionJukebox_triggered(bool)
{
	if (!core().project())
		return;

	if (m_jukebox) {
		m_jukebox->raise();
		m_jukebox->activateWindow();
		return;
	}

	// Not modal, so the music keeps playing while editing. Closing it stops the music.
	auto* widget = new PickerAudioWidget(lcf::rpg::Music(), this);
	auto* dialog = new PickerDialog(core().project()->projectData(), FileFinder::FileType::Music, widget, this);
	dialog->setAttribute(Qt::WA_DeleteOnClose);
	dialog->setWindowTitle(tr("Jukebox"));
	dialog->setBrowseOnly();
	dialog->setDirectoryAndFile(MUSIC, QString());
	dialog->show();
	m_jukebox = dialog;
}

void MainWindow::on_actionLayerLower_triggered()
{
	core().setLayer(Core::LOWER);
	updateLayerActions();
}

void MainWindow::on_actionLayerUpper_triggered()
{
	core().setLayer(Core::UPPER);
	updateLayerActions();
}

void MainWindow::on_actionLayerEvents_triggered()
{
	core().setLayer(Core::EVENT);
	updateLayerActions();
}

void MainWindow::on_actionZoomIn_triggered()
{
	if (static_cast<double>(currentScene()->scale()) < 8.0)
		currentScene()->setScale(currentScene()->scale()*2);
}

void MainWindow::on_actionZoomOut_triggered()
{
	if (static_cast<double>(currentScene()->scale()) > 0.125)
		currentScene()->setScale(currentScene()->scale()/2);
}

void MainWindow::on_actionZoom100_triggered()
{
	currentScene()->setScale(1.0);
}

void MainWindow::on_treeMap_itemDoubleClicked(QTreeWidgetItem *item, int column)
{
	Q_UNUSED(column)
	int map_id = item->data(1,Qt::DisplayRole).toInt();
	// The root node and areas have no map file
	if (!core().project()->projectData().isEditableMap(map_id))
		return;
	QGraphicsView *view = getView(map_id);
	ui->tabMap->setCurrentWidget(view);
	if (ui->tabMap->count() == 1)
		m_paletteScene->onChipsetChange();
}

void MainWindow::on_tabMap_tabCloseRequested(int index)
{
	if (!getTabScene(index))
		return;
	if (auto* panel = eventsPanel(getTabScene(index)->id()); panel && !panel->confirmPendingChanges())
		return;
	if (getTabScene(index)->isModified())
	{
		int result = QMessageBox::question(this,
										   tr("Save map changes"),
										   QString(tr("%1 has unsaved changes.\n"
										   "Do you want to save them before closing"
										   " it?")).arg(getTabScene(index)->mapName()),
										   QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
		switch (result)
		{
		case (QMessageBox::Yes):
			getTabScene(index)->Save();
			break;
		case (QMessageBox::No):
			break;
		case (QMessageBox::Cancel):
			return;
		}
	}
	removeView(getTabScene(index)->id());
}

void MainWindow::on_actionMapClose_triggered()
{
	int index = ui->tabMap->currentIndex();
	if (index != -1)
		on_tabMap_tabCloseRequested(index);
}

void MainWindow::on_tabMap_currentChanged(int index)
{
	ui->actionMapClose->setEnabled(index != -1);
	if (auto* scene = currentScene(); scene && m_eventPanels.contains(scene->id())) {
		m_eventsStack->setCurrentWidget(m_eventPanels[scene->id()]);
	} else {
		m_eventsStack->setCurrentWidget(m_noEvents);
	}
	if (index == -1)
	{
		core().setCurrentMapId(0);
		for (int i = 0; i < m_paletteScene->items().size(); i++)
			m_paletteScene->items()[i]->setVisible(false);
		return;
	}
	if (currentScene())
	{
		core().LoadChipset(currentScene()->chipsetId());
		core().setCurrentMapEvents(currentScene()->mapEvents());
		core().setCurrentMapId(currentScene()->id());
		ui->actionUndo->setEnabled(currentScene()->isModified());
		ui->actionMapSave->setEnabled(currentScene()->isModified());
		ui->actionMapRevert->setEnabled(currentScene()->isModified());
	}
}

void MainWindow::on_actionProjectImport_triggered()
{
	ImportProjectDialog dlg(this);
	dlg.setDefDir(core().defDir());
	dlg.exec();
	if (dlg.result() == QDialog::Accepted) {
		core().setDefDir(dlg.getDefDir());
		if (dlg.getProjectFolder() == QString())
			return;
		QDir d_gamepath(dlg.getDefDir()+dlg.getProjectFolder());
			if (d_gamepath.exists())
			{
				int response = QMessageBox::warning(this,
								tr("Game folder exist"),
								QString(tr("The folder %1 where you want to place your new game already exist.\n"
										"Do you want to delete this folder and all it's content?")
										).arg(dlg.getDefDir()+dlg.getProjectFolder()),
								QMessageBox::Ok,
								QMessageBox::Cancel);
				if (response == QMessageBox::Cancel)
					return;
				removeDir(dlg.getDefDir()+dlg.getProjectFolder(),
						  dlg.getDefDir()+dlg.getProjectFolder());
			}
			else
				d_gamepath.mkpath(".");
		core().setTileSize(16);
		ImportProject(dlg.getSourceFolder(), d_gamepath, dlg.getConvertXYZ());
	}
	m_settings.setValue(DEFAULT_DIR_KEY, dlg.getDefDir());
	update_actions();
}

void MainWindow::on_actionDebugRtpPath_triggered()
{
	RtpPathDialog dlg(this);
}

void MainWindow::on_actionZoom_triggered()
{
	core().setTool(Core::ZOOM);
}

void MainWindow::on_actionDrawPen_triggered()
{
	core().setTool(Core::PENCIL);
}

void MainWindow::on_actionDrawRectangle_triggered()
{
	core().setTool(Core::RECTANGLE);
}

void MainWindow::on_actionDrawCircle_triggered()
{
	core().setTool(Core::CIRCLE);
}

void MainWindow::on_actionDrawFill_triggered()
{
	core().setTool(Core::FILL);
}

void MainWindow::on_actionPlayTest_triggered()
{
	core().runGame();
}

void MainWindow::on_mapChanged()
{
	ui->actionMapRevert->setEnabled(true);
	ui->actionMapSave->setEnabled(true);
	ui->actionUndo->setEnabled(true);
	ui->tabMap->setTabText(ui->tabMap->currentIndex(), currentScene()->mapName()+" *");
}

void MainWindow::on_mapUnchanged()
{
	ui->actionMapRevert->setEnabled(false);
	ui->actionMapSave->setEnabled(false);
	ui->actionUndo->setEnabled(false);
	ui->tabMap->setTabText(ui->tabMap->currentIndex(), currentScene()->mapName());
}

void MainWindow::on_actionUndo_triggered()
{
	currentScene()->undo();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
	if (!saveAll())
		event->ignore();
	else
		QMainWindow::closeEvent(event);
}

bool MainWindow::saveAll()
{
	// Changes in the events panels first, applied they're map changes
	for (auto* panel : std::as_const(m_eventPanels)) {
		if (!panel->confirmPendingChanges()) {
			return false;
		}
	}
	bool need_save = false;
	for (int i = 0; i < ui->tabMap->count(); i++)
		if (getTabScene(i)->isModified())
		{
			need_save = true;
			break;
		}
	if (need_save)
	{
		int result = QMessageBox::question(this,
										   tr("Save map changes"),
										   tr("Some maps have unsaved changes.\n"
										   "Do you want to save them before closing them?"),
										   QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
		switch (result)
		{
		case (QMessageBox::Yes):
			for (int i = 0; i < ui->tabMap->count(); i++)
				getTabScene(i)->Save();
			break;
 //		case (No): do nothing;
		case (QMessageBox::Cancel):
			return false;
		}
	}

	if (core().project()) {
		core().project()->saveTreeMap();
	}

	return true;
}

void MainWindow::on_actionMapSave_triggered()
{
	if(currentScene()) {
		if (auto* panel = eventsPanel(currentScene()->id()); panel && !panel->confirmPendingChanges()) {
			return;
		}
		currentScene()->Save();
	}
}

void MainWindow::on_actionMapRevert_triggered()
{
	if (currentScene()) {
		if (auto* panel = eventsPanel(currentScene()->id())) {
			panel->discardChanges();
		}
		currentScene()->Load(true);
	}
}


void MainWindow::on_treeMap_currentItemChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous)
{
	Q_UNUSED(previous)

	if (!current)
	{
		ui->actionMapCopy->setEnabled(false);
		ui->actionMapDelete->setEnabled(false);
		return;
	}
}

void MainWindow::on_actionMapCopy_triggered()
{
	copiedMapId = ui->treeMap->currentItem()->data(1, Qt::DisplayRole).toInt();
	m_copiedMap = core().project()->projectDir().path() + (core().project()->projectType() == FileFinder::ProjectType::EasyRpg ? "/Map%1.emu" : "/Map%1.lmu");
	m_copiedMap = m_copiedMap.arg(QString::number(copiedMapId),
								  4, QLatin1Char('0'));
	ui->actionMapPaste->setEnabled(true);
}


void MainWindow::on_actionMapNew_triggered()
{
	QString template_file = qApp->applicationDirPath()+"/templates/Map0001.emu";
	QFileInfo f(template_file);

	if (!f.exists())
	{
		QMessageBox::critical(this,
							  tr("File not found"),
							  QString(tr("The file %1 can't be found. Please check if the templates directory is in the same directory as the editor executable.")).arg(template_file));
		return;
	}

	std::unique_ptr<lcf::rpg::Map> map = lcf::LMU_Reader::LoadXml(template_file.toStdString());
	lcf::rpg::MapInfo info;

	// Find first free map id
	for (int i = 1;;++i)
	{
		if (!m_treeItems.contains(i))
		{
			info.ID = i;
			info.name = ToDBString(tr("MAP%1").arg(QString::number(i),4, QLatin1Char('0')));
			break;
		}
	}

	info.type = lcf::rpg::TreeMap::MapType_map;
	info.parent_map = ui->treeMap->currentItem()->data(1, Qt::DisplayRole).toInt();
	if (info.parent_map == 0)
	{
		info.music_type = lcf::rpg::MapInfo::MusicType_event;
		info.background_type = lcf::rpg::MapInfo::BGMType_terrain;
		info.teleport = lcf::rpg::MapInfo::TriState_allow;
		info.escape = lcf::rpg::MapInfo::TriState_allow;
		info.save = lcf::rpg::MapInfo::TriState_allow;
	}

	int depth = 1;
	QTreeWidgetItem *curItem = ui->treeMap->currentItem();
	while (curItem->parent() != nullptr) {
		depth++;
		curItem = curItem->parent();
	}
	info.indentation = depth;

	core().project()->treeMap().maps.insert(core().project()->treeMap().maps.begin() + info.ID, info);
	QTreeWidgetItem *item = new QTreeWidgetItem();
	item->setData(1,Qt::DisplayRole,info.ID);
	item->setData(0,Qt::DisplayRole,ToQString(info.name));
	updateTreeIcon(item);
	m_treeItems[info.ID] = item;
	m_treeItems[info.parent_map]->addChild(item);
	QTreeWidgetItem *root = m_treeItems[0];
	QTreeWidgetItemIterator it(root);
	std::vector<int> tree_order;
	while (*it)
	{
		tree_order.push_back((*it)->data(1, Qt::DisplayRole).toInt());
		it++;
	}
	core().project()->treeMap().tree_order = tree_order;
	ui->treeMap->currentItem()->setExpanded(true);
	ui->treeMap->currentItem()->setSelected(false);
	item->setSelected(true);
	core().project()->saveTreeMap();
	QString path = core().project()->projectDir().path() + (core().project()->projectType() == FileFinder::ProjectType::EasyRpg ? "/Map%1.emu" : "/Map%1.lmu");
	path = path.arg(QString::number(info.ID), 4, QLatin1Char('0'));
	auto lcf_engine = lcf::GetEngineVersion(core().project()->database());
	if (core().project()->projectType() == FileFinder::ProjectType::EasyRpg) {
		lcf::LMU_Reader::SaveXml(path.toStdString(), *map, lcf_engine);
	} else {
		lcf::LMU_Reader::Save(path.toStdString(), *map, lcf_engine, core().project()->encoding().toStdString());
	}
	on_treeMap_itemDoubleClicked(item, 0);
}

void MainWindow::on_actionMapPaste_triggered()
{
	QFileInfo f(m_copiedMap);

	if (!f.exists())
	{
		QMessageBox::critical(this,
							  tr("File not found"),
							  QString(tr("The file %1 can't be found.")).arg(m_copiedMap));
		return;
	}

	std::unique_ptr<lcf::rpg::Map> map;
	if (core().project()->projectType() == FileFinder::ProjectType::EasyRpg) {
		map = lcf::LMU_Reader::LoadXml(m_copiedMap.toStdString());
	} else {
		map = lcf::LMU_Reader::Load(m_copiedMap.toStdString(), core().project()->encoding().toStdString());
	}
	lcf::rpg::MapInfo info;
	for (size_t i = 0; i < core().project()->treeMap().maps.size(); i++)
	{
		if (core().project()->treeMap().maps[i].ID == copiedMapId)
		{
			info = core().project()->treeMap().maps[i];
			break;
		}
	}

	// Find first free map id
	for (int i = 1;;++i)
	{
		if (!m_treeItems.contains(i))
		{
			info.ID = i;
			info.name = ToDBString(tr("MAP%1").arg(QString::number(i),4, QLatin1Char('0')));
			break;
		}
	}

	info.type = lcf::rpg::TreeMap::MapType_map;
	info.parent_map = ui->treeMap->currentItem()->data(1, Qt::DisplayRole).toInt();
	if (info.parent_map == 0)
	{
		if (info.music_type == lcf::rpg::MapInfo::MusicType_parent)
			info.music_type = lcf::rpg::MapInfo::MusicType_event;
		if (info.background_type == lcf::rpg::MapInfo::BGMType_parent)
			info.background_type = lcf::rpg::MapInfo::BGMType_terrain;
		if (info.teleport == lcf::rpg::MapInfo::TriState_parent)
			info.teleport = lcf::rpg::MapInfo::TriState_allow;
		if (info.escape == lcf::rpg::MapInfo::TriState_parent)
			info.escape = lcf::rpg::MapInfo::TriState_allow;
		if (info.save == lcf::rpg::MapInfo::TriState_parent)
			info.save = lcf::rpg::MapInfo::TriState_allow;
	}

	int depth = 1;
	QTreeWidgetItem *curItem = ui->treeMap->currentItem();
	while (curItem->parent() != nullptr) {
		depth++;
		curItem = curItem->parent();
	}
	info.indentation = depth;

	core().project()->treeMap().maps.insert(core().project()->treeMap().maps.begin() + info.ID, info);
	QTreeWidgetItem *item = new QTreeWidgetItem();
	item->setData(1,Qt::DisplayRole,info.ID);
	item->setData(0,Qt::DisplayRole,ToQString(info.name));
	updateTreeIcon(item);
	m_treeItems[info.ID] = item;
	m_treeItems[info.parent_map]->addChild(item);
	QTreeWidgetItem *root = m_treeItems[0];
	QTreeWidgetItemIterator it(root);
	std::vector<int> tree_order;
	while (*it)
	{
		tree_order.push_back((*it)->data(1, Qt::DisplayRole).toInt());
		it++;
	}
	core().project()->treeMap().tree_order = tree_order;
	ui->treeMap->currentItem()->setExpanded(true);
	ui->treeMap->currentItem()->setSelected(false);
	item->setSelected(true);
	core().project()->saveTreeMap();
	QString path = core().project()->projectDir().path() + (core().project()->projectType() == FileFinder::ProjectType::EasyRpg ? "/Map%1.emu" : "/Map%1.lmu");
	path = path.arg(QString::number(info.ID), 4, QLatin1Char('0'));
	auto lcf_engine = lcf::GetEngineVersion(core().project()->database());
	if (core().project()->projectType() == FileFinder::ProjectType::EasyRpg) {
		lcf::LMU_Reader::SaveXml(path.toStdString(), *map, lcf_engine);
	} else {
		lcf::LMU_Reader::Save(path.toStdString(), *map, lcf_engine, core().project()->encoding().toStdString());
	}
	on_treeMap_itemDoubleClicked(item, 0);
}

void MainWindow::on_actionMapDelete_triggered()
{
	int result = QMessageBox::question(this,
		tr("Delete map"),
		QString(tr("You are about to delete the selected map and its children.\nThis cannot be undone. Do you want to continue?")),
		QMessageBox::Yes | QMessageBox::No);

	if (result == QMessageBox::Yes) {
		removeMap(ui->treeMap->currentItem()->data(1, Qt::DisplayRole).toInt());

		core().project()->saveTreeMap();
	}
}

void MainWindow::removeMap(const int id)
{
	// First remove children maps
	for (int i = 0; i < m_treeItems[id]->childCount(); i++)
		removeMap(m_treeItems[id]->child(i)->data(1, Qt::DisplayRole).toInt());

	QString mapPath = core().project()->projectDir().path() + (core().project()->projectType() == FileFinder::ProjectType::EasyRpg ? "/Map%1.emu" : "/Map%1.lmu");

	mapPath = mapPath.arg(QString::number(id), 4, QLatin1Char('0'));

	if (QFileInfo(mapPath).exists())
		QFile::remove(mapPath);
	else
		qWarning() << QString(tr("file not found: %1")).arg(mapPath);

	for (unsigned int i = 0; i < core().project()->treeMap().maps.size(); i++)
	{
		if (core().project()->treeMap().maps[i].ID == id)
		{
			core().project()->treeMap().maps.erase(core().project()->treeMap().maps.begin()+i);
			break;
		}
	}

	for (unsigned int i = 0; i < core().project()->treeMap().tree_order.size(); i++)
	{
		if (core().project()->treeMap().tree_order[i] == id)
		{
			core().project()->treeMap().tree_order.erase(core().project()->treeMap().tree_order.begin()+i);
			break;
		}
	}

	QGraphicsView* view = m_views[id];
	if (view)
	{
		ui->tabMap->removeTab(ui->tabMap->indexOf(view));
		m_views.remove(id);
	}

	m_treeItems[id]->parent()->removeChild(m_treeItems[id]);
	m_treeItems.remove(id);
}

void MainWindow::on_actionMapProperties_triggered()
{
	if (!currentScene())
		return;

	currentScene()->editMapProperties(ui->treeMap->currentItem());
}

void MainWindow::on_actionSearch_triggered()
{
	if (!searchdialog) {
		return;
	}
	showSearchPanel();
	searchdialog->focusInput();
}

void MainWindow::showSearchPanel()
{
	m_searchDock->show();
	m_searchDock->raise();
}

void MainWindow::focusMap()
{
	if (QGraphicsView* view = qobject_cast<QGraphicsView*>(ui->tabMap->currentWidget())) {
		view->setFocus(Qt::OtherFocusReason);
	}
}

MainWindow* MainWindow::instance()
{
	return s_instance;
}

MapScene* MainWindow::openedScene(int id) const
{
	QGraphicsView* view = m_views.value(id);
	return view ? static_cast<MapScene*>(view->scene()) : nullptr;
}

void MainWindow::findUsages(EventReferences::Kind kind, int id)
{
	if (!core().project()) {
		return;
	}
	// A dialog that is open blocks the other windows and the panel, the
	// results go in a window on top of it
	SearchDialog* dialog = searchdialog;
	if (auto* modal = QApplication::activeModalWidget()) {
		dialog = new SearchDialog(core().project()->projectData(), *this, modal);
		dialog->setAttribute(Qt::WA_DeleteOnClose);
	}
	dialog->findUsages(kind, id);
}

bool MainWindow::openMapAt(int map_id, int x, int y)
{
	if (!core().project() || !core().project()->projectData().isEditableMap(map_id) || !m_treeItems.contains(map_id)) {
		return false;
	}
	openScene(map_id);
	auto* scene = currentScene();
	if (!scene || scene->id() != map_id) {
		return false;
	}
	ui->treeMap->setCurrentItem(m_treeItems[map_id]);
	selectTile(x, y);
	scene->centerOnTile(x, y);
	return true;
}

void MainWindow::openSearchResult(const ProjectSearch::Result& result, const NavLocation& origin)
{
	using Place = ProjectSearch::Result::Place;

	switch (result.place) {
		case Place::MapEvent:
			navigate({ NavLocation::Kind::MapEvent, result.map_id, 0, 0, result.id, result.page, result.line }, origin);
			return;
		case Place::CommonEvent:
			navigate({ NavLocation::Kind::CommonEvent, 0, 0, 0, result.id, 0, result.line }, origin);
			return;
		case Place::Troop:
			navigate({ NavLocation::Kind::Troop, 0, 0, 0, result.id, result.page, result.line }, origin);
			return;
		default:
			break;
	}

	// Database entries aren't in the history: the database dialog is modal
	execDatabase([&result](DatabaseDialog& dialog) {
		if (result.entry_type == "Item") {
			dialog.showItem(result.id);
		} else if (result.entry_type == "Skill") {
			dialog.showSkill(result.id);
		} else if (result.entry_type == "Enemy") {
			dialog.showEnemy(result.id);
		}
	});
}

void MainWindow::setupEventsPanel()
{
	m_eventsDock = new QDockWidget(tr("Events"), this);
	m_eventsDock->setObjectName("dockEvents");
	m_eventsDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
	m_eventsStack = new QStackedWidget(m_eventsDock);
	auto* none = new QLabel(tr("Open a map to see its events."), m_eventsStack);
	none->setAlignment(Qt::AlignCenter);
	m_noEvents = none;
	m_eventsStack->addWidget(m_noEvents);
	m_eventsDock->setWidget(m_eventsStack);
	addDockWidget(Qt::RightDockWidgetArea, m_eventsDock);
	resizeDocks({ m_eventsDock }, { 460 }, Qt::Horizontal);

	auto* toggle = m_eventsDock->toggleViewAction();
	toggle->setText(tr("Events Panel"));
	ui->menuView->addAction(toggle);
}

void MainWindow::setupSearchPanel()
{
	m_searchDock = new QDockWidget(tr("Search"), this);
	m_searchDock->setObjectName("dockSearch");
	m_searchDock->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
	// Under the map only, the side panels keep their height
	setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
	setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
	addDockWidget(Qt::BottomDockWidgetArea, m_searchDock);
	resizeDocks({ m_searchDock }, { 260 }, Qt::Vertical);
	m_searchDock->hide();

	auto* toggle = m_searchDock->toggleViewAction();
	toggle->setText(tr("Search Panel"));
	ui->actionSearch->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F));
	ui->menuView->addAction(toggle);
}

void MainWindow::setupPanelShortcuts()
{
	struct Panel {
		QString name;
		QDockWidget* dock;
		std::function<void()> focus;
	};
	const std::vector<Panel> panels = {
		{ tr("Map Tree"), ui->dockMapTree, [this] { ui->treeMap->setFocus(Qt::ShortcutFocusReason); } },
		{ tr("Palette"), ui->dockPalette, [this] { ui->graphicsPalette->setFocus(Qt::ShortcutFocusReason); } },
		{ tr("Events"), m_eventsDock, [this] {
			if (auto* panel = qobject_cast<EventsPanel*>(m_eventsStack->currentWidget())) {
				panel->focusList();
			}
		} },
		{ tr("Search"), m_searchDock, [this] {
			if (searchdialog) {
				searchdialog->focusInput();
			}
		} },
	};

	ui->menuView->addSeparator();
	for (size_t i = 0; i < panels.size(); ++i) {
		const auto& panel = panels[i];
		auto* action = ui->menuView->addAction(tr("Go to %1").arg(panel.name));
		action->setShortcut(QKeySequence(Qt::ALT | static_cast<Qt::Key>(Qt::Key_1 + i)));
		action->setToolTip(tr("Shows and focuses the panel, hides it when it has the focus"));
		connect(action, &QAction::triggered, this, [this, dock = panel.dock, focus = panel.focus] {
			togglePanel(dock, focus);
		});
	}
}

void MainWindow::togglePanel(QDockWidget* dock, const std::function<void()>& focus)
{
	const bool focused = dock->isVisible() && dock->isAncestorOf(QApplication::focusWidget());
	if (focused) {
		dock->hide();
		focusMap();
	} else {
		dock->show();
		dock->raise();
		focus();
	}
	// The View menu shows whether these two are visible
	ui->actionPaletteToggle->setChecked(ui->dockPalette->isVisible());
	ui->actionMapTreeToggle->setChecked(ui->dockMapTree->isVisible());
}

void MainWindow::setupNavigation()
{
	m_actionBack = new QAction(tr("Back"), this);
	m_actionBack->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
	m_actionBack->setToolTip(tr("Back (Alt+Left): where you were before going to a map, event or search result"));
	m_actionForward = new QAction(tr("Forward"), this);
	m_actionForward->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Right));
	m_actionForward->setToolTip(tr("Forward (Alt+Right)"));
	connect(m_actionBack, &QAction::triggered, this, &MainWindow::navigateBack);
	connect(m_actionForward, &QAction::triggered, this, &MainWindow::navigateForward);

	// After Search, in the toolbar and the Tools menu
	for (QWidget* widget : { static_cast<QWidget*>(ui->mainToolBar), static_cast<QWidget*>(ui->menuTools) }) {
		const auto actions = widget->actions();
		const qsizetype index = actions.indexOf(ui->actionSearch);
		QAction* before = index >= 0 && index + 1 < actions.size() ? actions[index + 1] : nullptr;
		widget->insertAction(before, m_actionBack);
		widget->insertAction(before, m_actionForward);
	}
	refreshIcons();
	updateNavigationActions();
}

void MainWindow::updateNavigationActions()
{
	m_actionBack->setEnabled(!m_back.isEmpty());
	m_actionForward->setEnabled(!m_forward.isEmpty());
}

NavLocation MainWindow::currentLocation()
{
	auto* scene = currentScene();
	if (!scene) {
		return {};
	}
	const QPoint tile = scene->locationTile();
	return NavLocation::map(scene->id(), tile.x(), tile.y());
}

void MainWindow::navigate(const NavLocation& target, const NavLocation& origin)
{
	if (!core().project()) {
		return;
	}
	const NavLocation from = origin.isValid() ? origin : currentLocation();
	if (from.isValid() && from != target && (m_back.isEmpty() || m_back.last() != from)) {
		m_back << from;
		while (m_back.size() > 100) {
			m_back.removeFirst();
		}
	}
	m_forward.clear();
	updateNavigationActions();
	// Last: going to an event opens its dialog and waits for it
	goTo(target);
}

void MainWindow::navigateBack()
{
	if (!core().project() || QApplication::activeModalWidget()) {
		return;
	}
	const NavLocation from = currentLocation();
	while (!m_back.isEmpty()) {
		const NavLocation location = m_back.takeLast();
		if (location == from) {
			continue;
		}
		if (from.isValid()) {
			m_forward << from;
		}
		updateNavigationActions();
		if (goTo(location)) {
			return;
		}
		// Gone, e.g. the map was deleted
		if (from.isValid()) {
			m_forward.removeLast();
		}
	}
	updateNavigationActions();
}

void MainWindow::navigateForward()
{
	if (!core().project() || QApplication::activeModalWidget()) {
		return;
	}
	const NavLocation from = currentLocation();
	while (!m_forward.isEmpty()) {
		const NavLocation location = m_forward.takeLast();
		if (location == from) {
			continue;
		}
		if (from.isValid()) {
			m_back << from;
		}
		updateNavigationActions();
		if (goTo(location)) {
			return;
		}
		if (from.isValid()) {
			m_back.removeLast();
		}
	}
	updateNavigationActions();
}

bool MainWindow::goTo(const NavLocation& location)
{
	using Kind = NavLocation::Kind;
	if (!core().project()) {
		return false;
	}

	switch (location.kind) {
		case Kind::Map:
			return openMapAt(location.map_id, location.x, location.y);
		case Kind::MapEvent: {
			if (!core().project()->projectData().isEditableMap(location.map_id) || !m_treeItems.contains(location.map_id)) {
				return false;
			}
			openScene(location.map_id);
			auto* scene = currentScene();
			if (!scene || scene->id() != location.map_id) {
				return false;
			}
			ui->treeMap->setCurrentItem(m_treeItems[location.map_id]);
			const auto& events = scene->map().events;
			auto ev = std::find_if(events.begin(), events.end(), [&](const auto& e) { return e.ID == location.id; });
			if (ev == events.end()) {
				return false;
			}
			selectTile(ev->x, ev->y);
			scene->centerOnTile(ev->x, ev->y);
			// In the events panel of the map, no dialog to close
			if (auto* panel = eventsPanel(location.map_id)) {
				m_eventsDock->show();
				m_eventsDock->raise();
				panel->showEvent(location.id, location.page, location.line);
			}
			return true;
		}
		case Kind::CommonEvent:
			execDatabase([&location](DatabaseDialog& dialog) {
				dialog.showCommonEvent(location.id, location.line);
			});
			return true;
		case Kind::Troop:
			execDatabase([&location](DatabaseDialog& dialog) {
				dialog.showTroop(location.id, location.page, location.line);
			});
			return true;
		case Kind::None:
			break;
	}
	return false;
}

void MainWindow::openScene(int mapID)
{
	this->on_treeMap_itemDoubleClicked(m_treeItems[mapID], 0);
}

void MainWindow::selectTile(int x, int y)
{
	if (currentScene())
	{
		core().setLayer(Core::EVENT);
		updateLayerActions();

		currentScene()->selectTile(x, y);
	}
}


QIcon MainWindow::themeIcon(const QString& name) const {
	QString theme = palette().color(QWidget::backgroundRole()).lightness() >= 128 ? ":/bright" : ":/dark";
	return QIcon(theme + "/" + name);
}

void MainWindow::setupMapTreeMenu() {
	ui->treeMap->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->treeMap, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
		auto* item = ui->treeMap->itemAt(pos);
		if (!item || !core().project()) {
			return;
		}
		const int map_id = item->data(1, Qt::DisplayRole).toInt();
		if (!core().project()->projectData().isEditableMap(map_id)) {
			return;
		}
		QMenu menu(this);
		connect(menu.addAction(tr("Open")), &QAction::triggered, this, [this, item] {
			on_treeMap_itemDoubleClicked(item, 0);
		});
		connect(menu.addAction(tr("Find Teleports to This Map")), &QAction::triggered, this, [this, map_id] {
			findUsages(EventReferences::Kind::Map, map_id);
		});
		menu.exec(ui->treeMap->viewport()->mapToGlobal(pos));
	});
}

void MainWindow::setupMapFilter() {
	m_mapFilter = new QLineEdit(ui->widgetBar2);
	m_mapFilter->setPlaceholderText(tr("Search maps by name or ID (Ctrl+F)"));
	m_mapFilter->setClearButtonEnabled(true);
	ui->widgetBar2->layout()->addWidget(m_mapFilter);
	// Tab moves from the search field to the tree, Shift+Tab back
	QWidget::setTabOrder(m_mapFilter, ui->treeMap);

	connect(m_mapFilter, &QLineEdit::textChanged, this, &MainWindow::filterMapTree);
	connect(m_mapFilter, &QLineEdit::returnPressed, this, &MainWindow::openFirstFilteredMap);

	auto* focus = new QAction(this);
	focus->setShortcut(QKeySequence::Find);
	focus->setShortcutContext(Qt::WindowShortcut);
	connect(focus, &QAction::triggered, this, [this]() {
		ui->dockMapTree->show();
		m_mapFilter->setFocus();
		m_mapFilter->selectAll();
	});
	addAction(focus);

	// Enter opens the selected map when the tree has focus
	for (auto key : {Qt::Key_Return, Qt::Key_Enter}) {
		auto* open = new QShortcut(QKeySequence(key), ui->treeMap, nullptr, nullptr, Qt::WidgetShortcut);
		connect(open, &QShortcut::activated, this, [this]() {
			if (auto* item = ui->treeMap->currentItem()) {
				on_treeMap_itemDoubleClicked(item, 0);
			}
		});
	}

	// Down in the search field moves to the tree, to pick a result with the keyboard
	auto* down = new QShortcut(QKeySequence(Qt::Key_Down), m_mapFilter, nullptr, nullptr, Qt::WidgetShortcut);
	connect(down, &QShortcut::activated, this, [this]() {
		ui->treeMap->setFocus(Qt::OtherFocusReason);
	});

	// Entering the tree from the search field (Down or Tab) selects a result
	connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old, QWidget* now) {
		if (old == m_mapFilter && now == ui->treeMap) {
			selectFilteredMap();
		}
	});
}

bool MainWindow::mapMatchesFilter(QTreeWidgetItem* item, const QString& needle) const {
	const int map_id = item->data(1, Qt::DisplayRole).toInt();
	if (map_id == 0 || item->isHidden()) {
		return false;
	}
	bool is_number = false;
	const int number = needle.toInt(&is_number);
	return needle.isEmpty() || (is_number && number == map_id) ||
		item->data(0, Qt::DisplayRole).toString().contains(needle, Qt::CaseInsensitive);
}

void MainWindow::selectFilteredMap() {
	const QString needle = m_mapFilter->text().trimmed();
	QTreeWidgetItem* current = ui->treeMap->currentItem();

	// Keep the selection when it is already a result
	if (current && (needle.isEmpty() ? !current->isHidden() : mapMatchesFilter(current, needle))) {
		return;
	}

	for (QTreeWidgetItemIterator it(ui->treeMap); *it; ++it) {
		if (mapMatchesFilter(*it, needle)) {
			ui->treeMap->setCurrentItem(*it);
			ui->treeMap->scrollToItem(*it);
			break;
		}
	}
}

bool MainWindow::filterMapTreeItem(QTreeWidgetItem* item, const QString& text) {
	bool child_match = false;
	for (int i = 0; i < item->childCount(); ++i) {
		// No short circuit: every child must update its visibility
		child_match = filterMapTreeItem(item->child(i), text) || child_match;
	}

	const int map_id = item->data(1, Qt::DisplayRole).toInt();
	bool is_number = false;
	const int number = text.toInt(&is_number);

	bool match = text.isEmpty()
		|| item->data(0, Qt::DisplayRole).toString().contains(text, Qt::CaseInsensitive)
		|| (is_number && map_id != 0 && number == map_id);

	// The root is always shown
	item->setHidden(!(match || child_match || map_id == 0));
	if (!text.isEmpty() && child_match) {
		item->setExpanded(true);
	}
	return match && map_id != 0 ? true : child_match;
}

void MainWindow::filterMapTree(const QString& text) {
	QTreeWidgetItem* root = ui->treeMap->topLevelItemCount() > 0 ? ui->treeMap->topLevelItem(0) : nullptr;
	if (!root) {
		return;
	}

	const QString needle = text.trimmed();

	if (!needle.isEmpty() && m_mapTreeExpanded.isEmpty()) {
		// Remember the expanded state before the filter changes it
		for (auto* item : m_treeItems) {
			m_mapTreeExpanded[item] = item->isExpanded();
		}
	}

	filterMapTreeItem(root, needle);

	if (needle.isEmpty() && !m_mapTreeExpanded.isEmpty()) {
		for (auto it = m_mapTreeExpanded.constBegin(); it != m_mapTreeExpanded.constEnd(); ++it) {
			// Items can be gone after the tree was rebuilt
			if (m_treeItems.values().contains(it.key())) {
				it.key()->setExpanded(it.value());
			}
		}
		m_mapTreeExpanded.clear();
		if (ui->treeMap->currentItem()) {
			ui->treeMap->scrollToItem(ui->treeMap->currentItem());
		}
	}
}

void MainWindow::openFirstFilteredMap() {
	const QString needle = m_mapFilter->text().trimmed();
	if (needle.isEmpty()) {
		return;
	}

	bool is_number = false;
	const int number = needle.toInt(&is_number);

	QTreeWidgetItem* found = nullptr;
	// An exact ID wins over name matches
	if (is_number && m_treeItems.contains(number) && number != 0) {
		found = m_treeItems[number];
	} else {
		for (QTreeWidgetItemIterator it(ui->treeMap); *it; ++it) {
			if ((*it)->data(1, Qt::DisplayRole).toInt() != 0 &&
					(*it)->data(0, Qt::DisplayRole).toString().contains(needle, Qt::CaseInsensitive)) {
				found = *it;
				break;
			}
		}
	}

	if (found) {
		ui->treeMap->setCurrentItem(found);
		ui->treeMap->scrollToItem(found);
		on_treeMap_itemDoubleClicked(found, 0);
	}
}

void MainWindow::updateTreeIcon(QTreeWidgetItem* item) {
	int map_id = item->data(1, Qt::DisplayRole).toInt();
	if (map_id != 0) {
		item->setToolTip(0, tr("Map ID: %1").arg(map_id, 4, 10, QChar('0')));
	}
	if (map_id == 0) {
		item->setIcon(0, themeIcon("folder"));
	} else if (core().project()->projectData().isEditableMap(map_id)) {
		item->setIcon(0, themeIcon("map"));
	} else {
		item->setIcon(0, themeIcon("map-area"));
	}
}

void MainWindow::on_actionAbout_triggered()
{
	QMessageBox::about(this, tr("About EasyRPG Editor"),
		tr("<h3>EasyRPG Editor</h3>"
		   "<p>Version %1<br>Revision %2</p>"
		   "<p>Editor for RPG Maker 2000/2003 and EasyRPG projects.</p>"
		   "<p>Licensed under the GNU GPL version 3 or later.</p>"
		   "<p><a href=\"https://easyrpg.org\">easyrpg.org</a> · "
		   "<a href=\"https://github.com/EasyRPG/Editor\">Source code</a></p>")
			.arg(Version::String(), Version::GitDescribe()));
}

void MainWindow::on_actionAboutQt_triggered()
{
	QApplication::aboutQt();
}

void MainWindow::refreshIcons() {
	auto set = [this](auto& action, const auto& icon) {
		return action->setIcon(themeIcon(icon));
	};

	// File
	set(ui->actionProjectNew, "project-new");
	set(ui->actionProjectOpen, "project-open");
	set(ui->actionProjectClose, "project-close");
	set(ui->actionQuit, "exit");

	// Map
	set(ui->actionMapProperties, "properties");
	set(ui->actionMapSave, "save");
	set(ui->actionMapRevert, "revert");
	set(ui->actionLayerEvents, "layer-event");
	set(ui->actionLayerUpper, "layer-high");
	set(ui->actionLayerLower, "layer-low");
	set(ui->actionZoom100, "zoom-original");
	set(ui->actionZoomIn, "zoom-in");
	set(ui->actionZoomOut, "zoom-out");
	set(ui->actionPaletteToggle, "palette");
	set(ui->actionMapTreeToggle, "tree");

	// Tilemap
	set(ui->actionDrawPen, "draw-pen");
	set(ui->actionDrawCircle, "draw-circle");
	set(ui->actionDrawRectangle, "draw-rectangle");
	set(ui->actionDrawFill, "draw-fill");
	set(ui->actionUndo, "edit-undo");
	set(ui->actionZoom, "zoom");

	// Map Tree
	set(ui->actionMapNew, "new");
	set(ui->actionMapCopy, "edit-copy");
	set(ui->actionMapPaste, "edit-paste");
	set(ui->actionMapDelete, "edit-delete");

	// Tools
	set(ui->actionDatabase, "database");
	set(ui->actionJukebox, "audio");
	set(ui->actionResourceManager, "resources");
	set(ui->actionSearch, "edit-find");
	if (m_actionBack) {
		set(m_actionBack, "go-previous");
		set(m_actionForward, "go-next");
	}

	// Other
	set(ui->actionGameDiskCreate, "gamedisk-create");
	set(ui->actionScriptEditor, "code");

	// Game
	set(ui->actionPlayTest, "play");
	set(ui->actionFullScreenToggle, "fullscreen");
	set(ui->actionTitleBackgroundToggle, "show-title");

	// Help
	set(ui->actionContents, "help-about");

	// Map tree items
	if (core().project()) {
		for (QTreeWidgetItem* item : std::as_const(m_treeItems)) {
			updateTreeIcon(item);
		}
	}
}
