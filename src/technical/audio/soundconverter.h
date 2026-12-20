/*
 * SPDX-FileCopyrightText: 2026 Linuxstopmotion contributors; see the AUTHORS file for details
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef SOUNDCONVERTER_H
#define SOUNDCONVERTER_H

#include "src/technical/audio/audioformat.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

/**
 * A sound converted to the given channels and sample rate, for playing or
 * mixing. Samples keep the range of int16_t, as floats.
 */
class SoundConverter {
	using sample_t = int16_t;
	std::shared_ptr<AudioFormat> sound;
	const int inChannels;
	const int outChannels;
	// source frames per output frame
	const double step;
	std::vector<sample_t> input;
	size_t inputBegin = 0;
	size_t inputEnd = 0;
	// output is interpolated between these two frames
	std::vector<float> current;
	std::vector<float> next;
	double position = 0;
	bool hasCurrent = false;
	bool hasNext = false;

	bool fill() {
		std::copy(input.begin() + inputBegin, input.begin() + inputEnd,
				input.begin());
		inputEnd -= inputBegin;
		inputBegin = 0;
		const int bytes = sound->fillBuffer(
				reinterpret_cast<char*>(input.data() + inputEnd),
				static_cast<int>((input.size() - inputEnd) * sizeof(sample_t)));
		inputEnd += bytes / sizeof(sample_t);
		return 0 < bytes;
	}
	bool fetch(std::vector<float>& frame) {
		while (inputEnd - inputBegin < size_t(inChannels)) {
			if (!fill())
				return false;
		}
		const sample_t* in = input.data() + inputBegin;
		inputBegin += inChannels;
		float left = in[0];
		float right = in[0];
		if (inChannels == 2 || inChannels == 4) {
			right = in[1];
		} else if (2 < inChannels) {
			// Vorbis order: front left, center, front right, ...
			const float center = in[1] * 0.7071f;
			left += center;
			right = in[2] + center;
		}
		if (outChannels == 1) {
			frame[0] = inChannels == 1? left : (left + right) / 2;
		} else {
			std::fill(frame.begin(), frame.end(), 0.0f);
			frame[0] = left;
			frame[1] = right;
		}
		return true;
	}
	void advance() {
		if (!hasNext) {
			hasCurrent = false;
			return;
		}
		current.swap(next);
		hasNext = fetch(next);
		if (!hasNext)
			next = current;
	}
public:
	SoundConverter(std::shared_ptr<AudioFormat> s, int channels, int rate)
		: sound(std::move(s)), inChannels(sound->channelCount()),
		  outChannels(channels),
		  step(0 < rate? double(sound->sampleRate()) / rate : 0),
		  input(4096), current(channels), next(channels) {
		if (0 < inChannels && 0 < step && 0 < outChannels) {
			input.resize(std::max<size_t>(input.size(), inChannels));
			hasCurrent = fetch(current);
			hasNext = hasCurrent && fetch(next);
			if (!hasNext)
				next = current;
		}
	}
	const AudioFormat* get() const {
		return sound.get();
	}
	/** Adds up to frameCount frames to out; returns how many were added. */
	int addTo(float* out, int frameCount) {
		int n = 0;
		for (; n != frameCount && hasCurrent; ++n) {
			const float f = static_cast<float>(position);
			for (int c = 0; c != outChannels; ++c)
				*out++ += current[c] + (next[c] - current[c]) * f;
			position += step;
			while (1.0 <= position && hasCurrent) {
				position -= 1.0;
				advance();
			}
		}
		return n;
	}
};

#endif
