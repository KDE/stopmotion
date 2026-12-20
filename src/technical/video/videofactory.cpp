/*
 * SPDX-FileCopyrightText: 2005-2014 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "videofactory.h"

#include "src/domain/animation/animationimpl.h"
#include "src/technical/util.h"
#include "src/technical/video/videoencoder.h"
#include "src/domain/filenamevisitor.h"
#include "stopmotion_debug.h"
#include "src/application/externalcommandwithtemporarydirectory.h"
#include "src/domain/animation/errorhandler.h"
#include "src/domain/animation/workspacefile.h"
#include "src/foundation/uiexception.h"
#include "src/technical/audio/oggvorbis.h"
#include "src/technical/audio/soundconverter.h"

#include <unistd.h>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <sstream>
#include <iomanip>
#include <memory>
#include <utility>
#include <vector>

#include <QFile>
#include <QString>
#include <QtEndian>

using namespace std;

VideoFactory::VideoFactory(const AnimationImpl *animation)
		: anim(animation) {
}


VideoFactory::~VideoFactory() {
}

class FileCopier : public FileNameVisitor {
	int index;
	const char* dir;
	// each sound with the number of its frame
	std::vector<std::pair<int, std::string>> soundList;
public:
	explicit FileCopier(const char* dirPath) : index(0), dir(dirPath) {
	}
	~FileCopier() override {
	}
	void visitImage(const char* p) override {
		std::ostringstream ss;
		ss << dir << "/" << std::setw(6) << std::setfill('0') << index;
		std::string path = ss.str();
		const char* ext = strrchr(p, '.');
		if (ext)
			path.append(ext);
		Util::linkOrCopyFile(path.c_str(), p);
		++index;
	}
	void visitSound(const char* p) override {
		// the sounds of a frame are visited after its image
		soundList.emplace_back(index - 1, p);
	}
	int frameCount() const {
		return index;
	}
	const std::vector<std::pair<int, std::string>>& sounds() const {
		return soundList;
	}
};

/**
 * Mixes the sounds into a 16-bit stereo WAV file as long as the video, each
 * starting with its frame.
 */
bool writeSoundTrack(const char* path,
		const std::vector<std::pair<int, std::string>>& sounds,
		int frameCount, int framesPerSecond) {
	const int rate = 44100;
	const int channels = 2;
	const qint64 length = qint64(frameCount) * rate / framesPerSecond;
	std::vector<float> mix(size_t(length) * channels, 0.0f);
	for (const auto& [frame, file] : sounds) {
		const qint64 start = qint64(frame) * rate / framesPerSecond;
		if (length <= start)
			continue;
		const char* slash = strrchr(file.c_str(), '/');
		WorkspaceFile wf(slash? slash + 1 : file.c_str());
		auto sound = std::make_shared<OggVorbis>();
		try {
			sound->setFilename(wf, *ErrorHandler::getThrower());
		} catch (UiException&) {
			qCWarning(STOPMOTION_LOG, "Cannot read sound %s", file.c_str());
			continue;
		}
		sound->open();
		SoundConverter converter(sound, channels, rate);
		converter.addTo(mix.data() + start * channels,
				static_cast<int>(length - start));
	}
	QByteArray data(mix.size() * sizeof(qint16), Qt::Uninitialized);
	char* out = data.data();
	for (float sample : mix) {
		qToLittleEndian(static_cast<qint16>(std::clamp(sample, -32768.0f, 32767.0f)), out);
		out += sizeof(qint16);
	}
	QByteArray header("RIFF");
	auto append32 = [&header](quint32 v) {
		char b[4];
		qToLittleEndian(v, b);
		header.append(b, 4);
	};
	auto append16 = [&header](quint16 v) {
		char b[2];
		qToLittleEndian(v, b);
		header.append(b, 2);
	};
	append32(36 + data.size());
	header.append("WAVEfmt ");
	append32(16);
	append16(1); // PCM
	append16(channels);
	append32(rate);
	append32(rate * channels * sizeof(qint16));
	append16(channels * sizeof(qint16));
	append16(16);
	header.append("data");
	append32(data.size());
	QFile f(QString::fromLocal8Bit(path));
	return f.open(QIODevice::WriteOnly) && f.write(header) == header.size()
			&& f.write(data) == data.size();
}

bool replaceText(string& text, const char* searchFor, const char* replaceWith) {
	int index = text.find(searchFor);
	if (index < 0)
		return false;
	int replaceLength = strlen(replaceWith);
	while (0 <= index) {
		text.replace(index, strlen(searchFor), replaceWith);
		index = text.find(searchFor, index + replaceLength);
	}
	return true;
}

std::string integerToString(int n) {
	std::stringstream stream;
	stream << n;
	return stream.str();
}

const char* VideoFactory::createVideoFile(VideoEncoder *encoder,
		int playbackSpeed) {
	std::string startCommand = encoder->getStartCommand();
	std::unique_ptr<ExternalCommandWithTemporaryDirectory> ec(
			new ExternalCommandWithTemporaryDirectory());
	const char* tmpDir = ec->getTemporaryDirectoryPath();
	if ( !startCommand.empty() ) {
		replaceText(startCommand, "$IMAGEPATH", tmpDir);
		if (!replaceText(startCommand, "$VIDEOFILE", encoder->getOutputFile())) {
			return nullptr;
		}
		replaceText(startCommand, "$opt", "");
		std::string playbackSpeedString = integerToString(playbackSpeed);
		replaceText(startCommand, "$FRAMERATE", playbackSpeedString.c_str());
		qCDebug(STOPMOTION_LOG, "Copying frames into temporary directory %s",
				tmpDir);
		FileCopier copier(tmpDir);
		anim->accept(copier);
		if (startCommand.find("$AUDIOFILE") != std::string::npos) {
			const std::string audioFile = std::string(tmpDir) + "/sound.wav";
			if (!writeSoundTrack(audioFile.c_str(), copier.sounds(),
					copier.frameCount(), std::max(playbackSpeed, 1))) {
				return nullptr;
			}
			replaceText(startCommand, "$AUDIOFILE", audioFile.c_str());
		}
		sync();
		ec->show();
		ec->run(QString::fromLocal8Bit(startCommand.c_str()));
		// deleted when its window is closed
		static_cast<void>(ec.release());
		return encoder->getOutputFile();
	}
	return nullptr;
}
