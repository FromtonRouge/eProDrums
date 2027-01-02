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

#include <QtGui/QIcon>

/**
 * Colored icons, readable on the light and dark themes and sharp at any size.
 */
namespace Icons
{
	enum Type
	{
		OPEN,
		SAVE,
		SAVE_AS,
		SESSION_OPEN,
		SESSION_SAVE,
		SESSION_REPLAY,
		EXPORT,
		CLOSE,
		ABOUT,
		HELP,
		SETTINGS,
		UNDO,
		REDO,
		LAYOUT,
		THEME,
		ADD,
		REMOVE,
		TEMPLATE,
		COPY,
		PASTE,
		TRASH,
		MOVE_UP,
		MOVE_DOWN,
		ZOOM_RESET,
		FUNCTION,
		PLAY,
		STOP,
		METRONOME,
		MIXER,
		SOUND,
		MUTED,
		SOLO,
		SOLO_ON,
		TRIGGER,
		DRUM,
		GRAPH,
		SLOTS,
		GAME,
		EDIT,
		ASSISTANT,
		PREVIOUS,
		NEXT,
		WAIT,
		PACK,
		SCORE_TEXT,		///< LilyPond text of a score
		SCORE_PDF,
		SLOT,			///< One slot of the list
		PAD_SETTINGS,
		TIMING,
		SONG,
		ANALYSIS,
		PROGRESS,
		LOGS,
		GUIDE,			///< A signpost: bubbles which show the way
		RECENT_GUIDES,

		// Tabs of the pad settings
		HI_HAT,
		CRASHES,
		FOOT_SPLASH,
		FLAMS,

		// In the order of SongTechniques::Technique: red for the hands, teal for the feet, purple for the rhythm
		FIRST_TECHNIQUE,
		FILLS = FIRST_TECHNIQUE,
		FILLS_WITH_KICK,
		SNARE_ROLLS,
		TOM_AND_CYMBAL_ROLLS,
		TWO_PAD_ROLLS,
		FAST_SNARE,
		SNARE_FLAMS,
		TOM_GROOVES,
		FAST_HI_HAT_OR_RIDE,
		GHOST_NOTES_AND_ACCENTS,
		DRUM_SOLOS,
		BLAST_BEATS,
		HI_HAT_OPENINGS,
		DISCO_BEATS,
		FAST_KICK,
		OFFBEAT_KICK,
		DOUBLE_PEDAL,
		TRIPLETS,
		SHUFFLE,
		NOT_IN_4_4,
		HARD_TO_READ,
		PLAYERS,
		TROPHY,

		// Lines of the mixer
		KICK_DRUM,
		SNARE_DRUM,
		BAND,
		GUITAR,
		BASS,
		KEYS,
		VOCALS,
		OTHER_SOUNDS,

		TYPE_COUNT
	};

	QIcon get(Type type);

	/// For a button which is blue when it is checked: its icon then has the color of its text, its own colors are not readable on the blue
	QIcon getCheckable(Type type);

	/// Icon of the application, with less details in the small sizes
	QIcon getApplication();
}
