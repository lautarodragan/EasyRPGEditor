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

#include "core.h"
#include "ui/main_window.h"
#include "ui/event/editor_check.h"
#include "version.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QSplashScreen>
#include <QTranslator>
#include <QTimer>
#include <QDebug>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStyleHints>

namespace {
void setupCommandLineParser(QCommandLineParser& parser) {
	parser.setApplicationDescription("Editor for RPG Maker 2000/2003 and EasyRPG projects");
	parser.addHelpOption();
	parser.addVersionOption();
	parser.addOption({"check-editors",
		"Open the command editors, event dialogs, map properties and database of the project "
		"and accept them without changes, printing what changes. Saves nothing. "
		"Exits with 1 if anything changed. For testing.", "project"});
}

// Handles --help and --version (both exit) without creating a window
void handleCommandLine(int& argc, char* argv[]) {
	QCoreApplication app(argc, argv);
	app.setApplicationName("EasyRPG Editor");
	app.setApplicationVersion(Version::Full());

	QCommandLineParser parser;
	setupCommandLineParser(parser);
	// Ignore errors: QApplication handles Qt options like -platform
	parser.parse(app.arguments());

	if (parser.isSet("version")) {
		parser.showVersion();
	}
	if (parser.isSet("help")) {
		parser.showHelp();
	}
}
}

int main(int argc, char *argv[]) {
	handleCommandLine(argc, argv);

	QApplication app(argc, argv);

	app.setApplicationName("EasyRPG Editor");
	app.setApplicationVersion(Version::Full());
	app.setOrganizationName("EasyRPG");
	app.setOrganizationDomain("easyrpg.org");

	// --help-all lists the Qt GUI options, which only exist with a QApplication
	if (app.arguments().contains("--help-all")) {
		QCommandLineParser parser;
		setupCommandLineParser(parser);
		parser.process(app);
	}

	{
		QCommandLineParser parser;
		setupCommandLineParser(parser);
		parser.parse(app.arguments());
		if (parser.isSet("check-editors")) {
			return checkEditors(parser.value("check-editors"));
		}
	}

	// show splash
	QPixmap logo(":/app/splash.png");
	QSplashScreen s(logo, Qt::WindowStaysOnTopHint);

	// Style setup
	bool force_dark = false;

	// Kirigami only loads a custom style when using a static build
	// Lets wait for upstream to improve this
#if defined(KIRIGAMI_STATIC)
	// Default to org.kde.breeze style (from qqc2-breeze style)
	if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
		const char* fstyle = "KIRIGAMI_FORCE_STYLE";
		if (qEnvironmentVariableIsEmpty(fstyle) || qEnvironmentVariableIntValue(fstyle) > 0) {
			// Built in EasyRPG Style (Theme.qml)
			qputenv("KIRIGAMI_FORCE_STYLE", "1");
			force_dark = true;
		}
		QQuickStyle::setStyle(QStringLiteral("org.kde.breeze"));
	}
#endif

	auto hints = app.styleHints();
	auto scheme_changed = [=]() {
		if (!force_dark && hints->colorScheme() == Qt::ColorScheme::Light) {
			QIcon::setThemeName("ezbright");
		} else {
			QIcon::setThemeName("ezdark");
		}
	};
	scheme_changed();
	QObject::connect(hints, &QStyleHints::colorSchemeChanged, scheme_changed);

	s.showMessage("EasyRPG Editor");
	//s.show();

#ifdef NDEBUG
	// close splash after 3 seconds for release
	QTimer::singleShot(3000, &s, &QWidget::close);
#endif

	// setup qml engine
	//auto engine = core().qmlEngine();

	/*engine->loadFromModule("org.easyrpg.editor", "MainWindow");
	if (engine->rootObjects().isEmpty()) {
		return -1;
	}*/

	// load translations
	s.showMessage("Loading translations...");
	app.processEvents();
	QTranslator t;
	bool found = false;
#ifndef NDEBUG
	// allow overwriting in debug builds
	QString e = getenv("EASYRPG_EDITOR_LANG_FILE");
	if (!e.isEmpty())
		found = t.load(e);
#endif
	if (!found)
		found = t.load(QLocale(), QLatin1String("easyrpg-editor"), QLatin1String("_"), QLatin1String(":/i18n"));
	if (found)
		app.installTranslator(&t);
	else
		qDebug() << "No translation(s) available.";

	// main window and project
	s.showMessage("Loading main window...");
	app.processEvents();
	MainWindow w;

	// a project folder on the command line, else the last opened project
	QCommandLineParser parser;
	parser.setApplicationDescription("EasyRPG Editor");
	parser.addHelpOption();
	parser.addPositionalArgument("project", QCoreApplication::translate("main", "Project folder to open (EasyRPG or RPG Maker 2000/2003)."), "[project]");
	parser.process(app);
	const QStringList args = parser.positionalArguments();
	if (!args.isEmpty()) {
		s.showMessage("Loading project...");
		app.processEvents();
		w.LoadProject(QDir(args.first()).absolutePath());
	} else {
		s.showMessage("Loading last project...");
		app.processEvents();
		w.LoadLastProject();
	}
	s.clearMessage();
	w.show();
#ifndef NDEBUG
	// close splash immediately in debug
	s.finish(&w);
#endif

	// into event loop
	return app.exec();
}
