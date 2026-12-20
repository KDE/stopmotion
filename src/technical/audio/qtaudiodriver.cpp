/*
 * SPDX-FileCopyrightText: 2017 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qtaudiodriver.h"
#include "stopmotion_debug.h"
#include "src/technical/audio/audioformat.h"
#include "src/technical/audio/soundconverter.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QMediaDevices>
#include <QIODevice>
#include <QAudioSink>

#include <cstdint>
#include <cstring>
#include <algorithm>
#include <limits>
#include <list>
#include <vector>

namespace {

template<typename T> void store(char* out, T value) {
	std::memcpy(out, &value, sizeof(T));
}

QAudioFormat chooseFormat(const QAudioDevice& device) {
	QAudioFormat format;
	format.setSampleRate(44100);
	format.setChannelCount(2);
	format.setSampleFormat(QAudioFormat::Int16);
	if (!device.isNull() && !device.isFormatSupported(format)) {
		const QAudioFormat preferred = device.preferredFormat();
		if (preferred.isValid())
			format = preferred;
	}
	return format;
}

}

class QtAudioDriver::Impl : public QIODevice {
	Q_OBJECT
	static const int maxFrames = 16384;
	QAudioFormat audioFormat;
	std::unique_ptr<QAudioSink> output;
	std::list<SoundConverter> sounds;
	std::vector<float> mix;
	void convert(const float* in, int count, char* out) const {
		const int bytes = audioFormat.bytesPerSample();
		for (int i = 0; i != count; ++i, out += bytes) {
			const float v = in[i];
			switch (audioFormat.sampleFormat()) {
			case QAudioFormat::UInt8:
				store(out, static_cast<uint8_t>(
						std::clamp(v / 256 + 128, 0.0f, 255.0f)));
				break;
			case QAudioFormat::Int16:
				store(out, static_cast<int16_t>(
						std::clamp(v, -32768.0f, 32767.0f)));
				break;
			case QAudioFormat::Int32:
				store(out, static_cast<int32_t>(
						std::clamp(double(v) * 65536, -2147483648.0, 2147483647.0)));
				break;
			case QAudioFormat::Float:
				store(out, std::clamp(v / 32768, -1.0f, 1.0f));
				break;
			default:
				std::memset(out, 0, bytes);
				break;
			}
		}
	}
public:
	Impl(const QAudioDevice& device, const QAudioFormat& format)
		: audioFormat(format),
		  output(std::make_unique<QAudioSink>(device, format)) {
		setOpenMode(ReadOnly);
	}
	~Impl() override {
	}
	void addSound(std::shared_ptr<AudioFormat> a) {
		// playing a sound again restarts it
		sounds.remove_if([&a](const SoundConverter& p) { return p.get() == a.get(); });
		a->reset();
		sounds.emplace_back(std::move(a), audioFormat.channelCount(),
				audioFormat.sampleRate());
		qCDebug(STOPMOTION_LOG, "Added sound");
		Q_EMIT readyRead();
	}
	bool isSequential() const override {
		return true;
	}
	// the sink reads only what is reported as available
	qint64 bytesAvailable() const override {
		const qint64 own = sounds.empty()? 0
				: qint64(maxFrames) * audioFormat.bytesPerFrame();
		return own + QIODevice::bytesAvailable();
	}
	qint64 readData(char *data, qint64 maxlen) override {
		const int bytesPerFrame = audioFormat.bytesPerFrame();
		const int channels = audioFormat.channelCount();
		if (bytesPerFrame <= 0)
			return 0;
		const int frames = static_cast<int>(std::min<qint64>(
				maxlen / bytesPerFrame, maxFrames));
		mix.assign(size_t(frames) * channels, 0.0f);
		int produced = 0;
		for (auto s = sounds.begin(); s != sounds.end(); ) {
			const int n = s->addTo(mix.data(), frames);
			produced = std::max(produced, n);
			if (n < frames)
				s = sounds.erase(s);
			else
				++s;
		}
		if (produced == 0) {
			qCDebug(STOPMOTION_LOG, "out of sound");
			return 0;
		}
		convert(mix.data(), produced * channels, data);
		qCDebug(STOPMOTION_LOG, "Sent %d frames", produced);
		return qint64(produced) * bytesPerFrame;
	}
	qint64 writeData(const char *, qint64) override {
		return 0;
	}
	void play() {
		// restarting would cut off the sounds that are playing
		if (output->state() != QAudio::ActiveState)
			output->start(this);
	}
	void stop() {
		output->stop();
	}
};

QtAudioDriver::QtAudioDriver() {
	const QAudioDevice device = QMediaDevices::defaultAudioOutput();
	impl = std::make_unique<Impl>(device, chooseFormat(device));
}

QtAudioDriver::~QtAudioDriver() {
}

void QtAudioDriver::play() {
}

void QtAudioDriver::playInThread() {
	impl->play();
}

void QtAudioDriver::addAudioFile(std::shared_ptr<AudioFormat> audioFile) {
	impl->addSound(std::move(audioFile));
}

bool QtAudioDriver::initialize() {
	return true;
}

void QtAudioDriver::shutdown() {
	impl->stop();
}

#include "qtaudiodriver.moc"
