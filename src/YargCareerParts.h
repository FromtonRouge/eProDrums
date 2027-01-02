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

#include "YargCareer.h"

#include <QtWidgets/QLabel>
#include <QtWidgets/QWidget>

#include <functional>

class QPainter;
class QVBoxLayout;
class Songs;

/// Small views of the careers for YARG
namespace YargCareerParts
{
	const QColor COLOR_DRUMS(232, 136, 28);
	const QColor COLOR_STARS(217, 154, 0);
	const QColor COLOR_DONE(15, 125, 108);

	/// "1 h 59 min", or "4 min"
	QString getTimeText(double seconds);

	/// "3:48"
	QString getLengthText(double seconds);

	/// "92 to 148", or only one number
	QString getRangeText(double min, double max, const std::function<QString(double)>& getText);

	/// "●●○○○○"
	QString getDrumsText(int drums);

	QLabel* createLabel(const QString& text, QWidget* pParent, bool bBold=false, bool bLight=false);

	/// Error, or the next thing to do, on a colored background
	QLabel* createNotice(const char* szName, QWidget* pParent);

	/// Number of a tier in a disc. @param number 0 for a bonus tier: a star
	void drawNumber(QPainter& rPainter, const QRectF& disc, int number, const QFont& font);

	/// "1 song", "5 songs"
	QString getSongsText(int count);

	/// One line, with "..." at the end if there is not enough room
	class ElidedLabel : public QLabel
	{
	public:
		ElidedLabel(const QString& text, bool bLight, QWidget* pParent);

		/// A bold title, which can be as narrow as needed: see setName()
		static ElidedLabel* createTitle(const char* szName, QWidget* pParent);
		void setName(const QString& name);

	protected:
		void paintEvent(QPaintEvent*) override;
	};

	/// Difficulty of the drums
	class Dots : public QWidget
	{
	public:
		explicit Dots(QWidget* pParent=nullptr);
		void setDrums(double drums);	///< -1 if it is not known
		void setEditable(const std::function<void(int drums)>& onChanged);	///< By the user, with the mouse or with the arrows
		QSize sizeHint() const override;
		QSize minimumSizeHint() const override {return sizeHint();}

	protected:
		void paintEvent(QPaintEvent*) override;
		void mousePressEvent(QMouseEvent* pEvent) override;
		void keyPressEvent(QKeyEvent* pEvent) override;

	private:
		void choose(int drums);

		double						_drums = -1;
		std::function<void(int)>	_onChanged;
	};

	/// Thin line for a progress
	class Bar : public QWidget
	{
	public:
		explicit Bar(QWidget* pParent=nullptr);
		void setValue(double value);	///< From 0 to 1
		QSize sizeHint() const override {return QSize(150, 6);}
		QSize minimumSizeHint() const override {return QSize(40, 6);}

	protected:
		void paintEvent(QPaintEvent*) override;

	private:
		double _value = 0;
	};

	/// A number with its name above
	class Tile : public QWidget
	{
	public:
		Tile(const QString& title, const QString& value, QWidget* pParent);

	protected:
		void paintEvent(QPaintEvent*) override;
	};

	/// Name of a song which opens its menu, as in the other panels
	class SongLink : public QLabel
	{
	public:
		/// @param bArtist On a second line
		SongLink(Songs* pSongs, const YargCareer::Song& song, bool bArtist, QWidget* pParent);

		QSize minimumSizeHint() const override {return QSize(60, QLabel::minimumSizeHint().height());}

	protected:
		void resizeEvent(QResizeEvent* pEvent) override;

	private:
		void updateText();

		YargCareer::Song	_song;
		bool				_bArtist;
	};

	class Cover : public QWidget
	{
	public:
		Cover(Songs* pSongs, const QString& songId, QWidget* pParent);

	protected:
		void paintEvent(QPaintEvent*) override;

	private:
		Songs*	_pSongs;
		QString	_songId;
	};

	/// Some choices on the same line
	class ChoiceControl : public QWidget
	{
	public:
		/// @param colors Of each choice when it is the current one, not valid for the one of the theme
		ChoiceControl(const QStringList& texts, const QList<QColor>& colors, QWidget* pParent);

		int getChoice() const {return _choice;}
		void setChoice(int choice);
		std::function<void()> onChanged;	///< By the user

		QSize sizeHint() const override;
		QSize minimumSizeHint() const override {return sizeHint();}

	protected:
		void paintEvent(QPaintEvent*) override;
		void mousePressEvent(QMouseEvent* pEvent) override;
		void keyPressEvent(QKeyEvent* pEvent) override;

	private:
		void choose(int choice);

		QStringList		_texts;
		QList<QColor>	_colors;
		int				_choice = 0;
	};

	/// Any, work on, or avoid
	class WishControl : public ChoiceControl
	{
	public:
		explicit WishControl(QWidget* pParent=nullptr);

		int getWish() const {return getChoice();}
		void setWish(int wish) {setChoice(wish);}
	};

	/// Short text on a colored background: a good surprise, or a bad one
	class Tag : public QLabel
	{
	public:
		Tag(const QString& text, bool bGood, QWidget* pParent);

	protected:
		void paintEvent(QPaintEvent*) override;

	private:
		QString	_text;
		bool	_bGood;
	};

	/// Two limits on the same line. At each end, there is no limit
	class RangeControl : public QWidget
	{
	public:
		RangeControl(int min, int max, int step, QWidget* pParent);

		/// 0 without a limit
		int getMin() const {return _values[0]<=_min ? 0 : _values[0];}
		int getMax() const {return _values[1]>=_max ? 0 : _values[1];}
		void setRange(int min, int max);
		std::function<void()> onChanged;	///< By the user

		QSize sizeHint() const override {return QSize(180, 24);}
		QSize minimumSizeHint() const override {return QSize(90, 24);}

	protected:
		void paintEvent(QPaintEvent*) override;
		void mousePressEvent(QMouseEvent* pEvent) override;
		void mouseMoveEvent(QMouseEvent* pEvent) override;
		void keyPressEvent(QKeyEvent* pEvent) override;

	private:
		double toX(int value) const;
		void move(int value);

		int	_min;
		int	_max;
		int	_step;
		int	_values[2];
		int	_current = 0;	///< Limit which is moved
	};

	/// How many songs are possible for each difficulty
	class CountsView : public QWidget
	{
	public:
		explicit CountsView(QWidget* pParent=nullptr);
		void setCounts(const std::vector<int>& counts);
		QSize sizeHint() const override;
		QSize minimumSizeHint() const override {return QSize(140, sizeHint().height());}

	protected:
		void paintEvent(QPaintEvent*) override;

	private:
		std::vector<int> _counts;
	};
}
