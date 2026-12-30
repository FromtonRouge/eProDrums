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

#include "SongTechniques.h"

#include <QtGui/QIcon>
#include <QtWidgets/QWidget>

#include <vector>

class QPainter;

/**
 * Icons of the techniques which make a song different from the other ones, see SongAnalysis::TechniqueLevels::getTags().
 */
namespace SongTags
{
	const int ICON_SIZE = 22;	///< In the lists, and in front of the name of a technique

	QIcon getIcon(int technique);

	/// Icons on the right of an area
	class Layout
	{
	public:
		/// @param tags The most important ones first: the other ones are not displayed if there is no room
		/// @param textWidth Wanted for the text on the left. Some icons stay displayed if it is too long
		Layout(const std::vector<int>& tags, const QRect& area, int textWidth);

		void draw(QPainter& rPainter) const;

		/// @return Technique at this position, -1 if there is none
		int find(const QPoint& position) const;

		int getCount() const {return int(_tags.size());}
		int getWidth() const;	///< With the space on the left, 0 without any icon
		QRect getRect(int technique) const;

	private:
		std::vector<int>	_tags;	///< In the order of the techniques
		QRect				_area;
		int					_size;
		int					_step;
	};

	/// "Snare rolls: 12"
	QString getToolTip(const SongTechniques& techniques, int technique, bool bActive);

	/// Mark "ELITE" after the title of a song which has a track for the Elite Drums. @param font The one of the list
	QSize getEliteSize(const QFont& font);

	/// Room that the mark takes after the title
	int getEliteWidth(const QFont& font);

	/// @param line Where the title is written. @param titleWidth Of the text which is drawn
	QRect getEliteRect(const QRect& line, int titleWidth, const QFont& font);

	/// @param color The one of the title
	void drawElite(QPainter& rPainter, const QRect& rect, const QFont& font, const QColor& color);

	QString getEliteToolTip();
}

/**
 * Icon in front of the name of a technique.
 */
class SongTagIcon : public QWidget
{
public:
	SongTagIcon(int technique, QWidget* pParent);

protected:
	void paintEvent(QPaintEvent* pEvent) override;

private:
	int _technique;
};

/**
 * Icons with their numbers, on several lines if needed.
 */
class SongTagsView : public QWidget
{
public:
	explicit SongTagsView(QWidget* pParent);

	/// @param shown Techniques to display
	void setTechniques(const SongTechniques& techniques, const std::vector<int>& shown);
	const std::vector<int>& getShown() const {return _shown;}

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;
	bool hasHeightForWidth() const override {return true;}
	int heightForWidth(int width) const override;

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	bool event(QEvent* pEvent) override;

private:
	/// Icon and number of each technique
	std::vector<QRect> getRects(int width) const;

private:
	SongTechniques		_techniques;
	std::vector<int>	_shown;
};
