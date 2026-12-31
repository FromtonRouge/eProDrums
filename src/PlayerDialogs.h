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

#include "Players.h"
#include "SongHistory.h"
#include "Statistics.h"

#include <QtWidgets/QDialog>

class QCheckBox;
class QComboBox;
class QPushButton;
class QRadioButton;
class QTreeWidget;

/// Small windows about the players
namespace PlayerDialogs
{
	/// "38 songs, 52 attempts"
	QString getPlayedText(int songCount, int attemptCount);

	/// "16 songs, Elite Drums"
	QString getProfileText(const SongHistory::Profile& profile);

	/// "Sam", or a text if YARG does not know the name
	QString getProfileName(const SongHistory::Profile& profile);

	/// All the players with their pictures. @param without This one is not in the list
	void fillCombo(QComboBox* pCombo, const Players& players, qint64 without=Players::GUEST);

	/// Bold title of a window
	QWidget* createTitle(const QString& text, QWidget* pParent);
}

/**
 * Several profiles of YARG have played on this computer: who uses them? It is asked once.
 */
class ProfilesDlg : public QDialog
{
	Q_OBJECT

signals:
	/// The user has answered: the players are changed
	void signalAnswered();

public:
	ProfilesDlg(Players& rPlayers, const std::vector<SongHistory::Profile>& profiles, QWidget* pParent=nullptr);

	/// "OK": the players are created, and each one has their profiles. @return Error message, empty if it is done
	QString apply();

private:
	struct Candidate
	{
		qint64				id;		///< GUEST: created if it is chosen
		QString				name;
		Players::Picture	picture;
	};

	Players&							_rPlayers;
	std::vector<SongHistory::Profile>	_profiles;
	std::vector<Candidate>				_candidates;	///< The first one is the player who already exists
	std::vector<QComboBox*>				_combos;		///< One for each profile
	bool								_bApplying = false;
};

/**
 * What a removed player has played is given to another one, or deleted.
 */
class RemovePlayerDlg : public QDialog
{
	Q_OBJECT

public:
	RemovePlayerDlg(const Players& players, qint64 player, int songCount, int attemptCount, QWidget* pParent=nullptr);

	/// @return Players::GUEST if everything is deleted
	qint64 getGiveTo() const;

private:
	QRadioButton*	_pRadioGive;
	QComboBox*		_pCombo;
};

/**
 * Somebody has played the exercises with the name of another player.
 */
class GiveAttemptsDlg : public QDialog
{
	Q_OBJECT

public:
	static const int PAUSE = 20;		///< Minutes between two sessions
	static const int MAX_SESSIONS = 200;

	/// Attempts which were played one after the other
	struct Session
	{
		QDateTime			first;
		QDateTime			last;
		std::vector<qint64>	attempts;
		QStringList			exercises;	///< Their names
	};

	/// @return The last session first
	static std::vector<Session> getSessions(const std::vector<Statistics::Attempt>& attempts);

	GiveAttemptsDlg(const Players& players, qint64 from, const Statistics& statistics, QWidget* pParent=nullptr);

	/// Of the sessions which are checked
	std::vector<qint64> getAttempts() const;
	qint64 getPlayer() const;

private:
	void updateSessions();
	void updateButton();

private:
	const Players&			_players;
	const Statistics&		_statistics;
	std::vector<Session>	_sessions;
	QComboBox*				_pComboFrom;
	QComboBox*				_pComboTo;
	QTreeWidget*			_pTree;
	QPushButton*			_pButtonGive;
};

/**
 * An export of another computer has the results of several players, or there are several players here: who are they?
 */
class ImportPlayersDlg : public QDialog
{
	Q_OBJECT

public:
	/// @param lines What is in the file
	ImportPlayersDlg(const Players& players, const Statistics::Import& found, const QStringList& lines, QWidget* pParent=nullptr);

	/// Never empty when the window is accepted
	Statistics::PlayerMap getPlayers() const;

	/// @return true if the user must choose
	static bool isNeeded(const Players& players, const Statistics::Import& found);

private:
	const Players&						_players;
	std::vector<Statistics::Player>		_imported;
	std::vector<QComboBox*>				_combos;
};
