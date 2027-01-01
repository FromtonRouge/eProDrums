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

#include "DrumSound.h"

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

	/// How strong the hit must be
	enum Force
	{
		FORCE_ANY,
		FORCE_GHOST,	///< Very soft
		FORCE_ACCENT	///< Louder than the notes around
	};

	struct Note
	{
		double	moment;		///< In the performance, with the repeats
		double	drawnMoment;///< In the drawing
		int		index;		///< See getNoteId()
		int		padType;	///< Pad::UNKNOWN if this instrument is not on the drum kit
		HiHat	hiHat;
		bool	bGrace;		///< First hit of a flam, just before the next note
		bool	bSecond;	///< Second hit of a note with a slash on its stem
		Force	force;
		double	roll;		///< Length of a roll: the user chooses the number of hits. 0 for the other notes
		DrumSound::Type sound = DrumSound::NORMAL; ///< Written in the score: rimshot, bell, China...
		bool	bStrong = false; ///< Accent added by eProDrums, see SongPassage: it is heard, but never checked
	};

	/// Part of the drawing played without a jump
	struct Segment
	{
		double begin;
		double end;
	};

	/// The time signature and the tempo can change in the score
	struct Measure
	{
		double	begin;		///< Negative for the first one if it is not complete
		double	length;
		int		beatCount;
		int		beatUnit;
		double	tempo;		///< Quarter notes per minute, 0 if it is not written
	};

	struct DrawnNote
	{
		int		index;
		double	moment;
	};

public:
	Score(): _length(0) {}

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

	/// Measures of the performance, the first one included even if it is not complete
	const std::vector<Measure>& getMeasures() const {return _measures;}
	int getMeasureCount() const {return int(_measures.size());}

	/// @return Index of the measure of the performance, always valid if the score is not empty
	int findMeasure(double moment) const {return find(_measures, moment);}

	/// Same thing in the drawing
	const std::vector<Measure>& getDrawnMeasures() const {return _drawnMeasures;}
	int findDrawnMeasure(double drawnMoment) const {return find(_drawnMeasures, drawnMoment);}

	/// Silence at the beginning of the first measure if it is not complete
	double getOffset() const {return _measures.empty() ? 0 : -_measures.front().begin;}

	double getTempo() const {return _measures.empty() ? 0 : _measures.front().tempo;}	///< At the beginning, in quarter notes per minute, 0 if it is not written

	/// @return true if the tempo is not the same in the whole score
	bool isTempoChanged() const;

	/**
	 * Where a score written from a song comes from: its music can be played with it.
	 * Written in comments of the source, without any path.
	 */
	struct Song
	{
		QString				id;			///< See SongHistory::getSongId()
		double				tempo = 0;	///< Tempo of the exercise at which the measures last as long as in the song
		std::vector<double>	times;		///< In s in the song: beginning of each measure of the performance, and end of the last one

		bool isEmpty() const {return times.empty();}

		/// Comments for the source
		QString write() const;

		/// @return Id of the song of a source, empty without a song. Fast: the times are not read
		static QString readId(const QString& source);

		/// @return The source of a score without these comments: the same notes are the same exercise, with or without its song
		static QString remove(const QString& source);

		/// @return The source "to" with the comments of the source "from", in the place of its own
		static QString copy(const QString& from, const QString& to);
	};

	/// Empty if the score does not come from a song, or if its measures are not the ones of the comments
	const Song& getSong() const;

	/// @param tempo At the beginning, in quarter notes per minute. The other ones change in the same way
	/// @return Duration of a measure of the performance, in seconds. With a song, each measure keeps the place it has in the song
	double getDuration(int measure, double tempo) const;
	double getDuration(double tempo) const;					///< Of the whole performance

	/// @return Moment in the drawing
	double getDrawnMoment(double moment) const;

	/// @return End in the drawing of the passage played at this moment, before a repeat, a D.S...: the next notes are somewhere else
	double getPassageEnd(double moment) const;

	/// Part of the performance in the same time of a repeat, with its endings
	struct Round
	{
		double	begin;	///< Until the next one
		int		repeat;	///< Another one if the repeat is played again after a D.S. or a D.C., 0 without a repeat
		int		number;	///< From 1
		int		count;	///< Written on the score
	};

	/// @param firstMeasure Of the performance, the other ones are not played
	/// @return The count is 1 if nothing is repeated in these measures at this moment
	Round getRound(double moment, int firstMeasure, int lastMeasure) const;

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

	/// @return A complete file if there are only the notes, or only the voices of one staff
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

	static std::vector<Repeat> removeCopies(const std::vector<Repeat>& repeats);
	static std::vector<Segment> computeSegments(const std::vector<Repeat>& repeats, double length, std::vector<Round>& rRounds);
	static int find(const std::vector<Measure>& measures, double moment);

private:
	QByteArray				_svg;
	QByteArray				_text;		///< File eprodrums.notes
	std::vector<Note>		_notes;
	std::vector<DrawnNote>	_drawnNotes;
	std::vector<Segment>	_segments;
	std::vector<Round>		_rounds;	///< Empty without a repeat
	std::vector<Measure>	_measures;
	std::vector<Measure>	_drawnMeasures;
	double					_length;
	mutable QString			_songSource;	///< Source read by getSong()
	mutable size_t			_songMeasures = 0;
	mutable bool			_bSongRead = false;
	mutable Song			_song;
};
