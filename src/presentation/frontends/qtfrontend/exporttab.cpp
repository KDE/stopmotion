/*
 * SPDX-FileCopyrightText: 2005-2017 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "src/presentation/frontends/qtfrontend/exporttab.h"
#include "src/presentation/frontends/qtfrontend/videofiledialog.h"

#include <cstdlib>
#include <algorithm>
#include <memory>

#include "graphics/icons/close.xpm"
#include "flexiblelineedit.h"
#include "src/foundation/preferencestool.h"
#include "stopmotion_debug.h"

#include <QSignalBlocker>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QTextEdit>
#include <QToolBox>


ExportTab::ExportTab(QWidget *parent) : QWidget(parent)
{
	addButton          = nullptr;
	removeButton       = nullptr;
	editButton         = nullptr;
	browseButton       = nullptr;
	yesButton          = nullptr;
	noButton           = nullptr;
	closeButton        = nullptr;
	encoderPrefs       = nullptr;
	encoderTable       = nullptr;
	startEncoder       = nullptr;
	stopEncoder        = nullptr;
	startEncoderLabel  = nullptr;
	stopEncoderLabel   = nullptr;
	defaultOutput      = nullptr;
	defaultOutputLabel = nullptr;
	askForOutput       = nullptr;
	infoText           = nullptr;

	makeGUI();
}


void ExportTab::makeGUI()
{
	infoText = new QTextEdit;
	infoText->setReadOnly(true);
	infoText->setMinimumWidth(440);
	infoText->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

	encoderTable = new QTableWidget;
	encoderTable->setColumnCount(2);
	encoderTable->setRowCount(0);
	encoderTable->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Maximum);
	encoderTable->setSelectionMode(QAbstractItemView::SingleSelection);
	encoderTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	encoderTable->verticalHeader()->setVisible(false);

	connect(encoderTable, &QTableWidget::currentCellChanged, this, &ExportTab::activeCellChanged);
	connect(encoderTable, &QTableWidget::cellChanged, this, &ExportTab::contentsChanged);

	addButton = new QPushButton(tr("&Add"));
	addButton->setFocusPolicy( Qt::NoFocus );
	connect(addButton, &QAbstractButton::clicked, this, &ExportTab::addEncoder );

	removeButton = new QPushButton(tr("&Remove"));
	connect( removeButton, &QAbstractButton::clicked, this, &ExportTab::removeEncoder );

	editButton = new QPushButton(tr("&Edit"));
	QObject::connect( editButton, &QAbstractButton::clicked, this, &ExportTab::editSettings );

	encoderPrefs = new QGroupBox;
	encoderPrefs->setTitle( tr("Encoder settings") );
	encoderPrefs->hide();

	closeButton = new QPushButton;
	closeButton->setIcon(QPixmap(closeicon));
	closeButton->setFlat(true);
	closeButton->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Minimum);
	connect( closeButton, &QAbstractButton::clicked,this, &ExportTab::closeSettings );

	askForOutput = new QLabel(
			tr("Do you want to be asked for an output file every time you choose to export?"));

	yesButton = new QRadioButton(tr("Yes"));
	yesButton->setChecked(true);
	yesButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	connect( yesButton, &QAbstractButton::clicked, this, &ExportTab::setYesButtonOn );

	noButton = new QRadioButton(tr("No"));
	noButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	noButton->setChecked(false);
	connect( noButton, &QAbstractButton::clicked, this, &ExportTab::setNoButtonOn );

	defaultOutputLabel = new QLabel( tr("Set default output file:"));
	defaultOutput = new FlexibleLineEdit;
	defaultOutput->setEnabled(false);
	connect( defaultOutput, &QLineEdit::textChanged,
			this, &ExportTab::setDefaultOutput );

	browseButton = new QPushButton(tr("Browse"));
	browseButton->setEnabled(false);
	browseButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	connect( browseButton, &QAbstractButton::clicked, this, &ExportTab::browseFiles );

	startEncoderLabel = new QLabel( tr("Start encoder:") );
	startEncoder = new FlexibleLineEdit;
	connect( startEncoder, &QLineEdit::textChanged,
			this, &ExportTab::updateStartString );

	stopEncoderLabel = new QLabel( tr("Stop encoder:") );
	stopEncoder = new FlexibleLineEdit;
	connect( stopEncoder, &QLineEdit::textChanged,
			this, &ExportTab::updateStopString );

	QVBoxLayout *mainLayout = new QVBoxLayout;
	mainLayout->addWidget(infoText);
	QVBoxLayout *buttonLayout = new QVBoxLayout;
	buttonLayout->setContentsMargins(0, 0, 0, 0);
	buttonLayout->setSpacing(2);
	buttonLayout->addStretch(1);
	buttonLayout->addWidget(addButton);
	buttonLayout->addWidget(removeButton);
	buttonLayout->addWidget(editButton);
	QHBoxLayout *encoderLayout = new QHBoxLayout;
	encoderLayout->addWidget(encoderTable);
	encoderLayout->addLayout(buttonLayout);
	mainLayout->addLayout(encoderLayout);
	mainLayout->addWidget(encoderPrefs);
	setLayout(mainLayout);

	QGridLayout *encoderPrefsLayout = new QGridLayout;
	encoderPrefsLayout->addWidget(closeButton, 0, 2);
	encoderPrefsLayout->addWidget(askForOutput, 0, 0, 1, 2);
	QHBoxLayout* hbLayout = new QHBoxLayout;
	hbLayout->addWidget(yesButton);
	hbLayout->addWidget(noButton);
	hbLayout->addStretch(1);
	encoderPrefsLayout->addLayout(hbLayout, 1, 1);
	encoderPrefsLayout->addWidget(defaultOutputLabel, 2, 0);
	hbLayout = new QHBoxLayout;
	hbLayout->addWidget(defaultOutput);
	hbLayout->addWidget(browseButton);
	encoderPrefsLayout->addLayout(hbLayout, 2, 1, 1, 2);
	encoderPrefsLayout->addWidget(startEncoderLabel, 3, 0);
	encoderPrefsLayout->addWidget(startEncoder, 3, 1, 1, 2);
	encoderPrefsLayout->addWidget(stopEncoderLabel, 4, 0);
	encoderPrefsLayout->addWidget(stopEncoder, 4, 1, 1, 2);
	encoderPrefs->setLayout(encoderPrefsLayout);
}


void ExportTab::initialize()
{
	qCDebug(STOPMOTION_LOG, "Initializing encoder settings");
	PreferencesTool *pref = PreferencesTool::get();

	int numEncoders = pref->getPreference("numEncoders", 0);
	encoderTable->setRowCount(numEncoders);
	for (int i = 0; i < numEncoders; ++i) {
		Preference name(QStringLiteral("encoderName%1").arg(i).toUtf8().constData(),"");
		encoderTable->setItem(i, 0, new QTableWidgetItem(QString::fromUtf8(name.get())) );
		Preference desc(QStringLiteral("encoderDescription%1").arg(i).toUtf8().constData(),"");
		encoderTable->setItem(i, 1, new QTableWidgetItem(QString::fromUtf8(desc.get())) );
		Preference start(QStringLiteral("startEncoder%1").arg(i).toUtf8().constData(), "");
		startEncoderStrings.push_back(QString::fromUtf8(start.get()));
		Preference stop(QStringLiteral("stopEncoder%1").arg(i).toUtf8().constData(), "");
		stopEncoderStrings.push_back(QString::fromUtf8(stop.get()));
		Preference output(QStringLiteral("outputFile%1").arg(i).toUtf8().constData(), "" );
		outputFiles.push_back( QString::fromUtf8(output.get()));
	}

	int active = pref->getPreference("activeEncoder", -1);
	if (active > -1) {
		encoderTable->setCurrentCell(active, 0);
	}
}


void ExportTab::resizeEvent(QResizeEvent *event)
{
	contentsChanged(0, 0);
	QWidget::resizeEvent(event);
}


void ExportTab::apply() {
	PreferencesTool *prefs = PreferencesTool::get();

	// Remove old preferences
	int numEncoders = prefs->getPreference("numEncoders", -1);
 	if (numEncoders > 0) {
		for (int i = 0; i < numEncoders; ++i) {
			prefs->removePreference(QStringLiteral("encoderName%1").arg(i).toUtf8().constData());
			prefs->removePreference(QStringLiteral("encoderDescription%1").arg(i).toUtf8().constData());
			prefs->removePreference(QStringLiteral("startEncoder%1").arg(i).toUtf8().constData());
			prefs->removePreference(QStringLiteral("stopEncoder%1").arg(i).toUtf8().constData());
			prefs->removePreference(QStringLiteral("outputFile%1").arg(i).toUtf8().constData());
		}
	}

	// Set new preferences
	numEncoders = encoderTable->rowCount();
	if (numEncoders > 0) {
		prefs->setPreference("numEncoders", numEncoders);
		prefs->setPreference("activeEncoder", encoderTable->currentRow());
		for (int i = 0; i < numEncoders; ++i) {
			prefs->setPreference(QStringLiteral("encoderName%1").arg(i).toUtf8().constData(),
					encoderTable->item(i, 0)->text().toUtf8().constData());
			prefs->setPreference(QStringLiteral("encoderDescription%1").arg(i).toUtf8().constData(),
					encoderTable->item(i, 1)->text().toUtf8().constData());
			prefs->setPreference(QStringLiteral("startEncoder%1").arg(i).toUtf8().constData(),
					startEncoderStrings[i].toUtf8().constData());
			prefs->setPreference(QStringLiteral("stopEncoder%1").arg(i).toUtf8().constData(),
					stopEncoderStrings[i].toUtf8().constData());
			prefs->setPreference(QStringLiteral("outputFile%1").arg(i).toUtf8().constData(),
					outputFiles[i].toUtf8().constData());
		}
	} else {
		prefs->setPreference("numEncoders", -1);
		prefs->setPreference("activeEncoder", -1);
	}
}


void ExportTab::addEncoder()
{
	int newRow = encoderTable->rowCount();
	encoderTable->setRowCount(newRow + 1);
	encoderTable->setItem(newRow, 0, new QTableWidgetItem(QString()));
	encoderTable->setItem(newRow, 1, new QTableWidgetItem(QString()));
	encoderTable->setCurrentCell(newRow, 0);

	startEncoderStrings.push_back(QString());
	stopEncoderStrings.push_back(QString());
	outputFiles.push_back(QString());
}


void ExportTab::removeEncoder()
{
	int selectedRow = encoderTable->currentRow();
	if (selectedRow >= 0) {
		startEncoderStrings.erase(startEncoderStrings.begin() + selectedRow);
		stopEncoderStrings.erase(stopEncoderStrings.begin() + selectedRow);
		outputFiles.erase(outputFiles.begin() + selectedRow);
		{
			// the vectors are shorter already
			QSignalBlocker blocker(encoderTable);
			encoderTable->removeRow(selectedRow);
		}
		contentsChanged(0, 0);
		activeCellChanged(0, 0);
	}
}


void ExportTab::contentsChanged(int, int)
{
	encoderTable->resizeColumnsToContents();
	int totalWidth = encoderTable->columnWidth(0) + encoderTable->columnWidth(1);
	int tableWidth = encoderTable->width() - 5;
	if ( totalWidth < tableWidth) {
		encoderTable->setColumnWidth( 1, tableWidth - encoderTable->columnWidth(0) );
	}
}


void ExportTab::activeCellChanged(int, int)
{
	if ( encoderPrefs->isVisible() ) {
		editSettings();
	}
}


void ExportTab::editSettings()
{
	int selected = encoderTable->currentRow();
	if (selected < 0) {
		closeSettings();
		return;
	}
	if (static_cast<int>(startEncoderStrings.size()) <= selected)
		return;
	editedRow = selected;
	startEncoder->setText(startEncoderStrings[selected]);
	stopEncoder->setText(stopEncoderStrings[selected]);
	if ( outputFiles[selected].isEmpty() ) {
		setYesButtonOn();
	}
	else {
		setNoButtonOn();
	}
	encoderPrefs->show();
}


void ExportTab::closeSettings( )
{
	editedRow = -1;
	encoderPrefs->hide();
}


void ExportTab::updateStartString(const QString &txt)
{
	if (isEditing())
		startEncoderStrings[editedRow] = txt;
}


void ExportTab::updateStopString(const QString &txt)
{
	if (isEditing())
		stopEncoderStrings[editedRow] = txt;
}


void ExportTab::setDefaultOutput(const QString &txt)
{
	if (isEditing())
		outputFiles[editedRow] = txt;
}


void ExportTab::setYesButtonOn()
{
	yesButton->setChecked(true);
	noButton->setChecked(false);
	defaultOutput->clear();
	defaultOutput->setEnabled(false);
	browseButton->setEnabled(false);
	if (isEditing())
		outputFiles[editedRow].clear();
}


void ExportTab::setNoButtonOn()
{
	noButton->setChecked(true);
	yesButton->setChecked(false);
	defaultOutput->setEnabled(true);
	browseButton->setEnabled(true);
	if (isEditing())
		defaultOutput->setText(outputFiles[editedRow]);
}


void ExportTab::browseFiles()
{
	QString file = VideoFileDialog::getSaveFileName(this, tr("Choose output file"),
			QString::fromLocal8Bit(qgetenv("PWD")));
	if ( !file.isEmpty() && isEditing() ) {
		outputFiles[editedRow] = file;
		defaultOutput->setText(file);
	}
}

void ExportTab::retranslateStrings()
{
	infoText->setHtml(
		QStringLiteral("<p>") + tr("Below you can set which program/process Stopmotion should use "
		"for encoding the currently active project to a video file.") + QStringLiteral("</p><p>") +
		tr("You should always use <b>$IMAGEPATH</b> and <b>$VIDEOFILE</b> to represent "
		"the image path and the video file, respectively.") + QStringLiteral("</p><p>") +
		tr("You can use <b>$FRAMERATE</b> to represent the frame rate currently in use "
				"in the project.") + QStringLiteral("</p><p>") +
		tr("You can use <b>$AUDIOFILE</b> to represent a WAV file with the sounds of "
				"the animation, as long as the video.") + QStringLiteral("</p><p>") +
		tr("Example with ffmpeg (jpeg images to mpeg4 video with sound):") + QStringLiteral("<br>") +
		QStringLiteral("ffmpeg -framerate $FRAMERATE -i $IMAGEPATH/%06d.jpg -i $AUDIOFILE "
		"-c:v mpeg4 -q:v 2 -c:a aac $VIDEOFILE"));

	QStringList lst;
	lst << tr("Name") << tr("Description");
	encoderTable->setHorizontalHeaderLabels(lst);

	addButton->setText( tr("&Add") );
	removeButton->setText( tr("&Remove") );
	editButton->setText( tr("&Edit") );

	askForOutput->setText(
			tr("Do you want to be asked for an output file every time you choose to export?"));

	yesButton->setText(tr("Yes"));
	noButton->setText(tr("No"));
	defaultOutputLabel->setText( tr("Set default output file:"));
	browseButton->setText(tr("Browse"));
	startEncoderLabel->setText(tr("Start encoder:"));
	stopEncoderLabel->setText(tr("Stop encoder:"));
}
