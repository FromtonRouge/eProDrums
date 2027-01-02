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

#include "SongInfo.h"

#include <QtCore/QString>
#include <QtWidgets/QWidget>

class ColumnFlow;
class QLabel;
class QVBoxLayout;
class Songs;

/**
 * Tab Song for a song which was never played: what to expect, and the patterns to work on before.
 */
class SongPreview : public QWidget
{
	Q_OBJECT

public:
	SongPreview(Songs* pSongs, QWidget* pParent);

	/// @param songId Empty for none
	void setSong(const QString& songId);
	const QString& getSong() const {return _songId;}

private:
	void updateSong();
	void updateCover();

private:
	Songs*			_pSongs;
	QString			_songId;
	QString			_infoPath;	///< Song of _info
	SongInfo		_info;
	QLabel*			_pLabelCover;
	QLabel*			_pLabelTitle;
	QLabel*			_pLabelInfo;
	QLabel*			_pLabelEstimate;
	QWidget*		_pContent;	///< Replaced each time
	ColumnFlow*		_pFlow;
};
