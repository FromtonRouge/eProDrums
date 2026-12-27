// ============================================================
// 
// This file is a part of the eProDrums rock band project
// 
// Copyright (C) 2012 by Vissale Neang <fromtonrouge at gmail dot com>
// 
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License as
// published by the Free Software Foundation; either version 2 of
// the License or (at your option) version 3 or any later version
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// 
// ============================================================ 
#include "MetronomeSounds.h"
#include "AudioOutput.h"

#include <QtCore/QFile>
#include <QtCore/QObject>

#include <algorithm>
#include <cmath>

QString ClickSound::setFile(const QString& newPath)
{
	const qint64 MAX_SIZE = 50*1024*1024;
	const double MAX_DURATION = 2; // s

	path = newPath;
	samples.reset();
	if (path.isEmpty())
	{
		return QString();
	}

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
	{
		return QObject::tr("This file can't be read");
	}
	if (file.size()>MAX_SIZE)
	{
		return QObject::tr("This file is too big");
	}
	const QByteArray data = file.readAll();
	const std::shared_ptr<std::vector<float>> pSamples(new std::vector<float>());
	if (!AudioOutput::decode(data.constData(), size_t(data.size()), MetronomeSounds::RATE, MAX_DURATION, *pSamples))
	{
		return QObject::tr("This file is not a sound (wav, flac or mp3)");
	}
	samples = pSamples;
	return QString();
}

MetronomeSounds::MetronomeSounds():
	clicks{ClickSound(0, 1760), ClickSound(-3, 1320), ClickSound(-9, 990), ClickSound(-9, 660)},
	shape(SHAPE_WOOD),
	length(40)
{
}

int MetronomeSounds::getLength(int sound, int rate) const
{
	const ClickSound& click = clicks[sound];
	return click.samples ? int(click.samples->size()*double(rate)/RATE) : length*rate/1000;
}

float MetronomeSounds::getSample(int sound, int position, int rate) const
{
	const double PI = 3.14159265358979323846;
	const double ATTACK = 0.0005;

	const ClickSound& click = clicks[sound];
	const double gain = std::pow(10., click.gain/20.);
	if (click.samples)
	{
		const size_t index = size_t(position*double(RATE)/rate);
		return index<click.samples->size() ? float(gain*(*click.samples)[index]) : 0.f;
	}

	const double t = double(position)/rate;
	const double phase = 2*PI*click.frequency*t;
	const double envelope = std::min(1., t/ATTACK)*std::exp(-t*5000/length);
	double value = 0;
	switch (shape)
	{
	case SHAPE_SINE:
		value = std::sin(phase);
		break;
	case SHAPE_TRIANGLE:
		value = 2/PI*std::asin(std::sin(phase));
		break;
	case SHAPE_SQUARE:
		value = std::sin(phase)>=0 ? 0.6 : -0.6; // As loud as the other ones
		break;
	default:
		value = std::sin(phase)+0.3*std::sin(3*phase);
		break;
	}
	return float(gain*envelope*value);
}
