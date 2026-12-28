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

#include <QtCore/QByteArray>
#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <map>
#include <vector>

/**
 * A drum score drawn by LilyPond, and the notes that must be played. See lilypond/eprodrums.ily for the ids of the drawing.
 * All the moments are in whole notes: 0.25 is a quarter note.
 */
class Score
{
public:
	/// Expected state of the hi-hat
	enum HiHat
	{
		HIHAT_ANY,
		HIHAT_CLOSED,
		HIHAT_HALF_OPEN,
		HIHAT_OPEN
	};

	struct Note
	{
		double	moment;		///< In the performance, with the repeats
		double	drawnMoment;///< In the drawing
		int		index;		///< See getNoteId()
		int		padType;	///< Pad::UNKNOWN if this instrument is not on the drum kit
		HiHat	hiHat;
		bool	bGrace;		///< First hit of a flam, just before the next note
	};

	/// Part of the drawing played without a jump
	struct Segment
	{
		double begin;
		double end;
	};

	struct DrawnNote
	{
		int		index;
		double	moment;
	};

public:
	Score(): _length(0), _drawnLength(0), _pickup(0), _tempo(0), _beatCount(4), _beatUnit(4) {}

	/**
	 * @param notes Content of the file eprodrums.notes
	 * @return Error message for the user, empty if there is no error
	 */
	QString load(const QByteArray& svg, const QByteArray& notes);

	bool isEmpty() const {return _notes.empty();}
	const QByteArray& getSvg() const {return _svg;} ///< Each id is unique, the next ones with the same name are name_2, name_3...

	/// In the order of the performance
	const std::vector<Note>& getNotes() const {return _notes;}
	const std::vector<DrawnNote>& getDrawnNotes() const {return _drawnNotes;}
	const std::vector<Segment>& getSegments() const {return _segments;}

	double getLength() const {return _length;}				///< Of the performance
	double getMeasureLength() const {return double(_beatCount)/_beatUnit;}

	/// Silence at the beginning of the first measure if it is not complete
	double getOffset() const {return _pickup>0 ? getMeasureLength()-_pickup : 0;}

	/// Measures of the performance, the first one included even if it is not complete
	int getMeasureCount() const;

	double getTempo() const {return _tempo;}				///< Quarter notes per minute, 0 if it is not written
	int getBeatCount() const {return _beatCount;}
	int getBeatUnit() const {return _beatUnit;}

	/// @return Moment in the drawing
	double getDrawnMoment(double moment) const;

	static QString getNoteId(int index) {return QString("note%1").arg(index);}

	QString title;
	QString instructions;
	QString source;			///< LilyPond file
	bool bDrawnTexts = false;	///< The title and the instructions are in the drawing

	QJsonObject toJson() const;
	QString fromJson(const QJsonObject& object);

	/**
	 * A score can contain a program (Scheme), or read other files.
	 * @return What is not only music, empty if the score is safe
	 */
	static QString findProgram(const QString& source);

	/// Reads the title and the instructions in the comments or in the header of the source
	void readTexts();

	/// @return A complete file if there are only the notes
	static QString complete(const QString& source, double tempo, int beatCount, int beatUnit);

private:
	struct Repeat
	{
		enum Type {START, END, ALTERNATIVE, SEGNO, CODA, FINE, DAL_SEGNO};

		double				moment;
		Type				type;
		int					value;	///< Count, or position of the alternative
		std::vector<int>	passes;
	};

	static std::vector<Segment> computeSegments(const std::vector<Repeat>& repeats, double length);

private:
	QByteArray				_svg;
	QByteArray				_text;		///< File eprodrums.notes
	std::vector<Note>		_notes;
	std::vector<DrawnNote>	_drawnNotes;
	std::vector<Segment>	_segments;
	double					_length;
	double					_drawnLength;
	double					_pickup;
	double					_tempo;
	int						_beatCount;
	int						_beatUnit;
};
