/*
 * SPDX-FileCopyrightText: 2026 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef VIDEOFILEDIALOG_H
#define VIDEOFILEDIALOG_H

#include <QCoreApplication>
#include <QString>

class QWidget;

class VideoFileDialog {
	Q_DECLARE_TR_FUNCTIONS(VideoFileDialog)
public:
	/**
	 * Asks for a video file to save. A name without extension gets the one
	 * of the selected file type, MP4 unless another one is chosen.
	 * @return The file, or an empty string if the user cancelled.
	 */
	static QString getSaveFileName(QWidget* parent, const QString& caption,
			const QString& dir);
};

#endif
