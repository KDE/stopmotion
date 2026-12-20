/*
 * SPDX-FileCopyrightText: 2026 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "videofiledialog.h"

#include <QFileDialog>
#include <QRegularExpression>
#include <QStringList>

QString VideoFileDialog::getSaveFileName(QWidget* parent,
		const QString& caption, const QString& dir) {
	QFileDialog dialog(parent, caption, dir);
	dialog.setAcceptMode(QFileDialog::AcceptSave);
	dialog.setNameFilters({
		tr("MP4 video (*.mp4)"),
		tr("Matroska video (*.mkv)"),
		tr("AVI video (*.avi)"),
		tr("All files (*)")
	});
	dialog.setDefaultSuffix(QStringLiteral("mp4"));
	QObject::connect(&dialog, &QFileDialog::filterSelected, &dialog,
			[&dialog](const QString& filter) {
		// no extension for all files
		static const QRegularExpression suffix(QStringLiteral("\\*\\.(\\w+)"));
		const QRegularExpressionMatch m = suffix.match(filter);
		dialog.setDefaultSuffix(m.hasMatch()? m.captured(1) : QString());
	});
	if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
		return QString();
	return dialog.selectedFiles().first();
}
