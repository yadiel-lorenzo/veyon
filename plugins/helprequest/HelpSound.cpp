// SPDX-License-Identifier: GPL-2.0-or-later

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <cmath>

#include <QByteArray>
#include <QDataStream>
#include <QIODevice>

#include <windows.h>
#include <mmsystem.h>
#else
#include <QApplication>
#endif

#include "HelpSound.h"


#ifdef Q_OS_WIN
// two bell-like notes as a WAV file
static QByteArray createSound()
{
	constexpr auto SampleRate = 44100;
	constexpr auto SampleCount = SampleRate * 9 / 10;
	constexpr auto SecondNoteStart = 0.18;
	constexpr auto Pi = 3.14159265358979323846;

	const auto note = [](double time, double frequency) {
		if (time < 0)
		{
			return 0.0;
		}
		const auto attack = qMin(1.0, time / 0.005);
		return attack * std::exp(-time * 6) *
			(std::sin(2 * Pi * frequency * time) + 0.3 * std::sin(4 * Pi * frequency * time) * std::exp(-time * 8));
	};

	QByteArray data;
	QDataStream stream(&data, QIODevice::WriteOnly);
	stream.setByteOrder(QDataStream::LittleEndian);

	constexpr auto DataSize = quint32(SampleCount * sizeof(qint16));
	stream.writeRawData("RIFF", 4);
	stream << quint32(36 + DataSize);
	stream.writeRawData("WAVEfmt ", 8);
	stream << quint32(16) << quint16(1) << quint16(1) << quint32(SampleRate) << quint32(SampleRate * sizeof(qint16))
		   << quint16(sizeof(qint16)) << quint16(16);
	stream.writeRawData("data", 4);
	stream << DataSize;

	for (int i = 0; i < SampleCount; ++i)
	{
		const auto time = double(i) / SampleRate;
		const auto fadeOut = qMin(1.0, double(SampleCount - i) / (SampleRate / 20));
		const auto value = fadeOut * (note(time, 880.0) + note(time - SecondNoteStart, 1318.5));
		stream << qint16(qBound(-1.0, value * 0.4, 1.0) * 32767);
	}

	return data;
}
#endif



void HelpSound::play()
{
#ifdef Q_OS_WIN
	// has to exist while the sound is being played
	static const auto sound = createSound();
	PlaySoundW(reinterpret_cast<LPCWSTR>(sound.constData()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
	QApplication::beep();
#endif
}
