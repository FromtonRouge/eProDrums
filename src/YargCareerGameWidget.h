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

#include <QtGui/QImage>
#include <QtWidgets/QWidget>

#include <functional>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class Songs;
class ToggleSwitch;
struct YargCareer;
class YargCareers;

/**
 * What YARG shows during a career: its pictures, the message when a tier opens, and the place where its songs are played.
 */
class YargCareerGameWidget : public QWidget
{
	Q_OBJECT

public:
	YargCareerGameWidget(Songs* pSongs, QWidget* pParent);

	/// Nothing moves if the tiers are the same
	void setCareer(const YargCareer& career);

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	class Row;
	class Picture;

	void createRows(const YargCareer& career);
	void edit(const std::function<void(YargCareer&)>& change);
	void select(int tier);		///< Index, or -1 for the whole career
	void choosePicture();
	void updatePreview(const YargCareer& career);

private:
	Songs*				_pSongs;
	YargCareers&		_rCareers;
	QString				_id;
	int					_selected;
	QStringList			_tierIds;	///< The ones which have a row

	ToggleSwitch*		_pSwitches[3];
	QWidget*			_pRows;		///< Replaced when the tiers change
	std::vector<Row*>	_rows;
	QLabel*				_pLabelPicture;
	Picture*			_pPicture;
	std::pair<QString, QImage>	_own;	///< Last picture of the user, by file
	QPushButton*		_pButtonPicture;
	QPushButton*		_pButtonCovers;
	QWidget*			_pDialog;	///< What YARG shows
	QLabel*				_pLabelDialogTitle;
	QLabel*				_pLabelDialog;
	Picture*			_pDialogPicture;
};
