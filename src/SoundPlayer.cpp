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

#include "SoundPlayer.h"
#include "OpusFile.h"

#include <algorithm>

SoundPlayer::SoundPlayer(QObject* pParent):QObject(pParent)
{
}

SoundPlayer::~SoundPlayer()
{
	if (_pOutput)
	{
		_pOutput->stop();
	}
}

void SoundPlayer::play(const std::vector<float>& samples)
{
	if (_pOutput)
	{
		_pOutput->stop();
		_pOutput.reset();
	}
	std::shared_ptr<Sound> pSound = std::make_shared<Sound>();
	pSound->samples.resize(samples.size()/OpusFile::CHANNELS);
	for (size_t i=0; i<pSound->samples.size(); ++i)
	{
		float sum = 0;
		for (int channel=0; channel<OpusFile::CHANNELS; ++channel)
		{
			sum += samples[i*OpusFile::CHANNELS+size_t(channel)];
		}
		pSound->samples[i] = sum/OpusFile::CHANNELS;
	}
	_pSound = pSound;
	_pOutput = AudioOutput::create();
	if (!_pOutput)
	{
		emit signalFinished();
		return;
	}

	// In the thread of the output: the sound is only read there
	_pOutput->start([this, pSound](float* pSamples, int count, int rate, long long)
	{
		const double step = double(OpusFile::RATE)/rate;
		const size_t size = pSound->samples.size();
		for (int i=0; i<count; ++i)
		{
			const size_t index = size_t(pSound->position);
			if (index+1<size)
			{
				const float ratio = float(pSound->position-double(index));
				pSamples[i] = pSound->samples[index]*(1-ratio)+pSound->samples[index+1]*ratio;
				pSound->position += step;
			}
			else
			{
				pSamples[i] = 0;
			}
		}
		if (size_t(pSound->position)+1>=size && !pSound->bFinished.exchange(true))
		{
			QMetaObject::invokeMethod(this, [this, pSound]()
			{
				if (_pSound==pSound)
				{
					stop();
				}
			}, Qt::QueuedConnection);
		}
	}, [this, pSound](const std::string&)
	{
		QMetaObject::invokeMethod(this, [this, pSound]()
		{
			if (_pSound==pSound)
			{
				stop();
			}
		}, Qt::QueuedConnection);
	});
}

void SoundPlayer::stop()
{
	if (_pOutput)
	{
		_pOutput->stop();
		_pOutput.reset();
		_pSound.reset();
		emit signalFinished();
	}
}
