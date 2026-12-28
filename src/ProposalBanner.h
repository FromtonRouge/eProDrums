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

#include <QtWidgets/QFrame>

class QLabel;

/**
 * Change of the settings which waits for the user, at the top of the main window: asked by an assistant, or found with the last exercise.
 */
class ProposalBanner : public QFrame
{
	Q_OBJECT

signals:
	void signalAnswered(bool bAccepted);

public:
	explicit ProposalBanner(QWidget* pParent=nullptr);
	virtual ~ProposalBanner();

	/// Replaces the previous one
	/// @param text Rich text
	/// @param bWait The buttons wait a little: a double click on the previous proposal must not accept this one
	void show(const QString& title, const QString& text, bool bWait=false);

private:
	QLabel*		_pLabelTitle;
	QLabel*		_pLabel;
	QWidget*	_pButtons;
};
