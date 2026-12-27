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

#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>

#include <vector>

class MidiMessage;
class MidiSession;

/**
 * Last hits received from the drum kit, before any processing.
 */
class HitHistory : public QObject
{
	Q_OBJECT

public:
	struct Hit
	{
		int time;		///< In ms, never decreases
		int channel;
		int note;
		int velocity;
	};
	typedef std::vector<Hit> List;

	static const size_t MAX_HITS = 5000;
	static const char* const CSV_HEADER;

signals:
	void changed();

public:
	HitHistory(QObject* pParent=NULL);
	virtual ~HitHistory();

	const List& getHits() const {return _hits;}
	void clear();

	/**
	 * @return hit of a message, with its time in the history
	 */
	Hit createHit(const MidiMessage& msg) const;

	/**
	 * Replace the hits by the ones of a session.
	 */
	void setHits(const MidiSession& session);

	/**
	 * @return true if some hits were received since the last save
	 */
	bool isModified() const {return _bModified;}

	/**
	 * Save and load a csv file.
	 * @return error message, empty if there is no error
	 */
	QString save(const QString& filePath);
	QString load(const QString& filePath);

public slots:
	void onMidiIn(const MidiMessage&);

private:
	List	_hits;
	int		_timeOffset;
	bool	_bModified;
};
