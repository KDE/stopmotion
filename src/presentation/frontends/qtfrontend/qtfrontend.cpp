/*
 * SPDX-FileCopyrightText: 2005-2017 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "qtfrontend.h"

#include "frontends/frontend.h"
#include "src/application/externalcommand.h"
#include "src/presentation/frontends/qtfrontend/mainwindowgui.h"
#include "src/foundation/preferencestool.h"
#include "stopmotion_debug.h"
#include "src/foundation/uiexception.h"
#include "src/domain/animation/workspacefile.h"
#include "src/domain/domainfacade.h"

#include <QApplication>
#include <QLabel>
#include <KMessageBox>
#include <QCoreApplication>
#include <KGuiItem>
#include <KStandardGuiItem>
#include <QProgressDialog>
#include <QProgressBar>
#include <QRegularExpression>
#include <QStatusBar>
#include <QTimer>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <unistd.h>
#include <cstdio>
#include <cassert>
#include <string>

const char* QtFrontend::VERSION = STOPMOTION_VERSION;

QtFrontend::QtFrontend(int &argc, char **argv) {
	stApp = new QApplication(argc, argv);
	QApplication::setDesktopFileName(QStringLiteral("org.kde.stopmotion"));

	mw = new MainWindowGUI(stApp);
	mw->setWindowTitle(QStringLiteral("Stopmotion"));
	mw->showMaximized();

	try {
		initializePreferences();
		PreferencesTool::get()->flush();
	} catch (UiException& ex) {
		// the frontend is not registered yet
		handleException(ex);
	}

	mw->ConstructUI();

	progressDialog = nullptr;
	progressBar = nullptr;
	infoText = nullptr;
	timer = nullptr;
}


QtFrontend::~QtFrontend() {
	delete mw;
	mw = nullptr;
	delete stApp;
	stApp = nullptr;
}


int QtFrontend::run(int, char **) {
	QObject::connect( stApp, &QGuiApplication::lastWindowClosed, stApp, &QCoreApplication::quit );
	return stApp->exec();
}


void QtFrontend::showProgress(ProgressMessage message, int numOperations) {
	QString msg = tr("Please wait...");
	switch (message) {
	case connectingCamera:
		msg = tr("Connecting camera...");
		break;
	case importingFramesFromDisk:
		msg = tr("Importing frames from disk");
		break;
	case exporting:
		msg = tr("Exporting...");
		break;
	case restoringProject:
		msg = tr("Restoring project...");
		break;
	case savingScenesToDisk:
		msg = tr("Saving scenes to disk...");
		break;
	}
	if (numOperations > 0) {
		progressDialog = new QProgressDialog(msg, tr("Cancel"), 0,
				numOperations, mw);
		progressDialog->show();
	} else {
		progressBar = new QProgressBar;
		progressBar->setFixedWidth(150);
		infoText = new QLabel(msg);
		mw->statusBar()->addWidget(infoText);
		mw->statusBar()->addWidget(progressBar);
		timer = new QTimer();
		connect( timer, &QTimer::timeout, this, &QtFrontend::updateProgressBar );
        timer->start(10);
	}
}


void QtFrontend::hideProgress() {
	if (progressDialog) {
		progressDialog->hide();
		delete progressDialog;
		progressDialog = nullptr;
	} else if (progressBar) {
		timer->stop();
		progressBar->hide();
		mw->statusBar()->removeWidget(progressBar);
		mw->statusBar()->removeWidget(infoText);
		delete progressBar;
		progressBar = nullptr;
		delete infoText;
		infoText = nullptr;
		delete timer;
		timer = nullptr;
	}
}


void QtFrontend::updateProgress(int numOperationsDone) {
	if (progressDialog) {
		progressDialog->setValue(numOperationsDone);
	}
}


void QtFrontend::setProgressInfo(const char *text) {
	if (progressDialog) {
		progressDialog->setLabelText(QString::fromUtf8(text));
	}
}


bool QtFrontend::isOperationAborted() {
	if (progressDialog) {
		return progressDialog->wasCanceled();
	}
	return false;
}


void QtFrontend::processEvents() {
	stApp->processEvents();
}


void QtFrontend::updateProgressBar() {
    int p = progressBar->value();
    progressBar->setValue(++p);
}

long fileSize(const char* filePath) {
	FILE* fh = fopen(filePath, "r");
	if (!fh)
		return -1;
	long result = -1;
	if (0 == fseek(fh, 0, SEEK_END)) {
		result = ftell(fh);
	}
	fclose(fh);
	return result;
}

bool QtFrontend::loadPreferencesFrom(PreferencesTool* prefs, const char* path) {
	if (prefs->load(path))
		return true;
	if (0 == access(path, R_OK)) {
		// file exists and is readable
		if (fileSize(path) < 40) {
			// not worth keeping a file this small
			return false;
		}
		const KMessageBox::ButtonCode ret = KMessageBox::warningContinueCancel(nullptr,
				tr("The file %1 seems to be corrupt, it's contents will be lost if you continue. Do you want to continue?").arg(QString::fromLocal8Bit(path)),
				tr("Lose corrupt file"), KStandardGuiItem::cont(),
				KStandardGuiItem::cancel(), QString(),
				KMessageBox::Notify | KMessageBox::Dangerous);
		if (ret != KMessageBox::Continue)
			throw CriticalError();
	}
	return false;
}

void QtFrontend::initializePreferences() {
	qCDebug(STOPMOTION_LOG, "Loading preferencestool");

	PreferencesTool *prefs = PreferencesTool::get();
	WorkspaceFile preferencesFile(WorkspaceFile::preferencesFile);
	WorkspaceFile oldPrefsFile(WorkspaceFile::preferencesFileOld);

	WorkspaceFile::ensureStopmotionDirectoriesExist();

	bool dirty = false;
	bool oldIsDirty = true;
	if (!loadPreferencesFrom(prefs, preferencesFile.path())) {
		dirty = true;
		qCWarning(STOPMOTION_LOG, "Did not load new prefs");
		if (loadPreferencesFrom(prefs, oldPrefsFile.path())) {
			oldIsDirty = false;
		} else {
			qCWarning(STOPMOTION_LOG, "Did not load old prefs");
			prefs->setDefaultPreferences(VERSION);
			setDefaultPreferences(prefs);
		}
	}
	if (!prefs->isVersion(VERSION)) {
		bool useNewPrefsFile = askQuestion(Frontend::useNewerPreferences);
		if (useNewPrefsFile) {
			// keep the old preferences in the .OLD file
			prefs->setSavePath(oldPrefsFile.path(), oldIsDirty);
			prefs->flush();
			// Create new default preferences, including the new version
			prefs->setDefaultPreferences(VERSION);
			setDefaultPreferences(prefs);
		} else {
			// Use and update old preferences
			prefs->setVersion(VERSION);
			updateOldPreferences(prefs);
		}
		dirty = true;
	}
	prefs->setSavePath(preferencesFile.path(), dirty);
	prefs->flush();
}


namespace {
struct DefaultEncoder {
	const char* name;
	const char* description;
	const char* command;
};

// $AUDIOFILE holds the sounds of the animation
const DefaultEncoder defaultEncoders[] = {
	{
		"ffmpeg H.264",
		QT_TRANSLATE_NOOP("QtFrontend", "Exports to H.264 video with sound"),
		// H.264 needs an even width and height
		"ffmpeg -y -framerate $FRAMERATE -i \"$IMAGEPATH/%06d.jpg\" -i \"$AUDIOFILE\" "
		"-vf \"pad=ceil(iw/2)*2:ceil(ih/2)*2\" -c:v libx264 -crf 18 -pix_fmt yuv420p "
		"-c:a aac -b:a 192k \"$VIDEOFILE\""
	},
	{
		"ffmpeg MPEG-4",
		QT_TRANSLATE_NOOP("QtFrontend", "Exports to MPEG-4 video with sound"),
		"ffmpeg -y -framerate $FRAMERATE -i \"$IMAGEPATH/%06d.jpg\" -i \"$AUDIOFILE\" "
		"-c:v mpeg4 -q:v 2 -c:a aac -b:a 192k \"$VIDEOFILE\""
	}
};

void setEncoder(PreferencesTool* prefs, int index, const DefaultEncoder& e) {
	auto key = [index](const char* name) {
		return QStringLiteral("%1%2").arg(QLatin1String(name)).arg(index).toUtf8();
	};
	prefs->setPreference(key("encoderName").constData(), e.name);
	prefs->setPreference(key("encoderDescription").constData(),
			QCoreApplication::translate("QtFrontend", e.description).toUtf8().constData());
	prefs->setPreference(key("startEncoder").constData(), e.command);
	prefs->setPreference(key("stopEncoder").constData(), "");
}
}

void QtFrontend::setDefaultPreferences(PreferencesTool *prefs) {
	assert(prefs != nullptr);
	qCDebug(STOPMOTION_LOG, "Setting default preferences");

	// Default import options ------------------------------------------------
	prefs->setPreference("numberofimports", 5);
	prefs->setPreference("activedevice", 1);

	// Default import option 1
	prefs->setPreference("importname0", tr("vgrabbj").toUtf8().constData());
	prefs->setPreference("importdescription0",
			tr("The simplest setting. Fairly slow").toUtf8().constData());
	prefs->setPreference("importprepoll0",
			"vgrabbj -f $IMAGEFILE -d $VIDEODEVICE -b -D 0 -i vga");
	prefs->setPreference("importstartdaemon0", "");
	prefs->setPreference("importstopdaemon0", "");

	// Default import option 2
	prefs->setPreference("importname1", tr("vgrabbj VGA daemon").toUtf8().constData());
	prefs->setPreference("importdescription1",
			tr("Starts vgrabbj as a daemon. Pretty fast.").toUtf8().constData());
	prefs->setPreference("importprepoll1", "");
	prefs->setPreference("importstartdaemon1",
			"vgrabbj -f $IMAGEFILE -d $VIDEODEVICE -b -D 0 -i vga -L250000");
	prefs->setPreference("importstopdaemon1",
			"kill $(pidof vgrabbj)");

	// Default import option 3
	prefs->setPreference("importname2", tr("uvccapture").toUtf8().constData());
	prefs->setPreference("importdescription2",
			tr("Grabbing from V4L2 devices").toUtf8().constData());
	prefs->setPreference("importprepoll2",
			"uvccapture -d$VIDEODEVICE -x640 -y480 -o$IMAGEFILE");
	prefs->setPreference("importstartdaemon2", "");
	prefs->setPreference("importstopdaemon2", "");

	// Default import option 4
	prefs->setPreference("importname3", tr("videodog singleshot").toUtf8().constData());
	prefs->setPreference("importdescription3",
			tr("Videodog.").toUtf8().constData());
	prefs->setPreference("importprepoll3",
			"videodog -x 640 -y 480 -w 3 -d $VIDEODEVICE -j -f $IMAGEFILE");
	prefs->setPreference("importstartdaemon3", "");
	prefs->setPreference("importstopdaemon3", "");

	// Default import option 5
	prefs->setPreference("importname4", tr("dvgrab").toUtf8().constData());
	prefs->setPreference("importdescription4",
			tr("Grabbing from DV-cam.").toUtf8().constData());
	prefs->setPreference("importprepoll4", "");
	prefs->setPreference("importstartdaemon4",
			"dvgrab --format jpeg --jpeg-overwrite --jpeg-temp $(tempfile) "
			"--every 25 $IMAGEFILE &");
	prefs->setPreference("importstopdaemon4",
			"kill -2 $(pidof dvgrab)");
	// -----------------------------------------------------------------------

	// Default export options ------------------------------------------------
	const int count = static_cast<int>(std::size(defaultEncoders));
	prefs->setPreference("numEncoders", count);
	prefs->setPreference("activeEncoder", 0);
	for (int i = 0; i != count; ++i)
		setEncoder(prefs, i, defaultEncoders[i]);
}

void QtFrontend::handleException(UiException& e) {
	bool unhandled = false;
	switch (e.error()) {
	case UiException::IsWarning:
		switch (e.warning()) {
		case UiException::unsupportedImageType:
			KMessageBox::error(nullptr,
					tr("Only JPEG image files can be added to the animation"), tr("Unsupported image file type"));
			return;
		case UiException::invalidAudioFormat:
			KMessageBox::error(nullptr,
					tr("Perhaps it is corrupt."), tr("The selected audio file could not be loaded"));
			return;
		case UiException::couldNotOpenFile:
			KMessageBox::error(nullptr,
					tr("The file %1 could not be opened").arg(e.string()), tr("Cannot open the selected file for reading"));
			return;
		case UiException::failedToCopyFilesToWorkspace:
			KMessageBox::error(nullptr,
					tr("Failed to copy the following files to the workspace (~/.stopmotion): %1").arg(e.string()), tr("Could not copy file to workspace"));
			return;
		case UiException::failedToInitializeAudioDriver:
			KMessageBox::error(nullptr,
					tr("Sound will not work until this is corrected"), tr("Failed to initialize audio driver"));
			break;
		case UiException::failedToWriteToPreferencesFile:
			KMessageBox::error(nullptr,
					tr("Could not write preferences to file: %1").arg(e.string()), tr("Failed to write preferences"));
			break;
		default:
			unhandled = true;
			break;
		}
		break;
	case UiException::failedToGetExclusiveLock:
		KMessageBox::error(nullptr,
				tr("Failed to get exclusive lock on command.log. Perhaps Stopmotion is already running."), tr("Stopmotion cannot be started."));
		break;
	case UiException::preferencesFileUnreadable:
		KMessageBox::error(nullptr,
				tr("Preferences file %1 is unreadable. Please correct this and try again.").arg(e.string()), tr("Preferences file cannot be read"));
		break;
	case UiException::preferencesFileMalformed:
		KMessageBox::error(nullptr,
				tr("Preferences file %1 is not a valid XML preferences file. Please correct this or delete the file and try again.").arg(e.string()), tr("Preferences file cannot be read"));
		break;
	case UiException::ArbitraryError:
		KMessageBox::error(nullptr, QString::fromLocal8Bit(e.what()), tr("Fatal"));
		break;
	default:
		unhandled = true;
		break;
	}
	if (unhandled) {
		KMessageBox::error(nullptr,
				tr("Please raise a bug report."), tr("Stopmotion threw an exception it could not handle."));
		throw CriticalError();
	}
}

void QtFrontend::reportWarning(const char *message) {
	KMessageBox::error(nullptr, QString::fromUtf8(message), tr("Warning"));
}

void QtFrontend::updateOldPreferences(PreferencesTool *prefs) {
	// Replace all occurrences of '(DEFAULTPATH)' with '$IMAGEFILE'  (version 0.3 and 0.4)
	// Replace all occurrences of '/dev/xxx' with $VIDEODEVICE (version < 0.7)
	static const QRegularExpression videoDevice(
			QStringLiteral("/dev/(v4l/){0,1}video[0-9]{0,1}"));
	int numImports = prefs->getPreference("numberofimports", 1);
	for (int i = 0; i < numImports; ++i) {
		Preference startPref(QStringLiteral("importstartdaemon%1")
				.arg(i).toUtf8().constData(), "");
		std::string start(startPref.get());
		int index = start.find("(DEFAULTPATH)");
		if (index != -1) {
			start.replace(index, (int) strlen("(DEFAULTPATH)"),
					std::string("$IMAGEFILE"));
		}
		QString s = QString::fromStdString(start);
		s.replace( videoDevice, QStringLiteral("$VIDEODEVICE") );
		prefs->setPreference( QStringLiteral("importstartdaemon%1")
				.arg(i).toUtf8().constData(), s.toUtf8().constData());

		Preference prepollPref(QStringLiteral("importprepoll%1")
				.arg(i).toUtf8().constData(), "");
		std::string prepoll(prepollPref.get());
		index = prepoll.find("(DEFAULTPATH)");
		if (index != -1) {
			prepoll.replace(index, (int) strlen("(DEFAULTPATH)"),
					std::string("$IMAGEFILE"));
		}
		QString ss = QString::fromStdString(prepoll);
		ss.replace( videoDevice, QStringLiteral("$VIDEODEVICE") );
		prefs->setPreference( QStringLiteral("importprepoll%1").arg(i).toUtf8().constData(), ss.toUtf8().constData());
	}

	auto startCommand = [](int i) {
		Preference start(QStringLiteral("startEncoder%1").arg(i).toUtf8().constData(), "");
		return QString::fromUtf8(start.get());
	};
	int numEncoders = std::max(prefs->getPreference("numEncoders", 0), 0);
	// the former default asked for an impossible bit rate of 6 kbit/s
	const QString oldFfmpeg = QStringLiteral("ffmpeg -y -framerate $FRAMERATE -i "
			"\"$IMAGEPATH/%06d.jpg\" -codec:v mpeg4 -b:v 6k \"$VIDEOFILE\"");
	for (int i = 0; i != numEncoders; ++i) {
		if (startCommand(i) == oldFfmpeg) {
			QString command = oldFfmpeg;
			command.replace(QLatin1String("-b:v 6k"), QLatin1String("-q:v 2"));
			prefs->setPreference(QStringLiteral("startEncoder%1").arg(i).toUtf8().constData(),
					command.toUtf8().constData());
		}
	}

	// add the current default entries, which export the sounds, too
	int h264 = -1;
	for (const DefaultEncoder& e : defaultEncoders) {
		int found = -1;
		for (int i = 0; i != numEncoders && found < 0; ++i) {
			if (startCommand(i) == QLatin1String(e.command))
				found = i;
		}
		if (found < 0) {
			setEncoder(prefs, numEncoders, e);
			found = numEncoders++;
		}
		if (h264 < 0)
			h264 = found;
	}
	prefs->setPreference("numEncoders", numEncoders);

	// avconv is not developed any more; use ffmpeg with H.264 instead
	const int active = prefs->getPreference("activeEncoder", -1);
	if (0 <= active && active < numEncoders
			&& startCommand(active).startsWith(QLatin1String("avconv "))) {
		prefs->setPreference("activeEncoder", h264);
	}
}


bool QtFrontend::askQuestion(Question question) {
	QString text;
	switch (question) {
	case useNewerPreferences:
		text = tr(
				"A newer version of the preferences file with few more default\n"
				"values exists. Do you want to use this one? (Your old preferences\n "
				"will be saved in ~/.stopmotion/preferences.xml.OLD)");
		break;
	}
	// the old preferences stay the default
	const KMessageBox::ButtonCode ret = KMessageBox::questionTwoActions(nullptr,
			text, tr("Question"), KGuiItem(tr("Use New Preferences")),
			KGuiItem(tr("Keep Old Preferences")), QString(),
			KMessageBox::Notify | KMessageBox::Dangerous);
	return ret == KMessageBox::PrimaryAction;
}


int QtFrontend::runExternalCommand(const char *command) {
	ExternalCommand *ec = new ExternalCommand;
	ec->show();
	ec->run( QString::fromLocal8Bit(command) );
	return 0;
}


void QtFrontend::setUndoRedoEnabled() {
	mw->activateMenuOptions();
}

void QtFrontend::openProject(const char* file) {
	mw->openProject(file);
}
