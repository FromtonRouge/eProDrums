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

#include <QtCore/QStringList>
#include <QtGui/QColor>
#include <QtWidgets/QWidget>

#include <cmath>
#include <limits>
#include <vector>

/**
 * A small chart with the colors of the theme: stacked columns, or lines. One value of each series for each label of the axis.
 * It is only drawn when it is displayed, and nothing moves in it: it costs nothing while the user plays.
 */
class ChartView : public QWidget
{
	Q_OBJECT

public:
	enum Kind
	{
		COLUMNS,	///< The series are stacked
		LINES
	};

	/// Of the last point of a line
	enum State
	{
		NORMAL,
		GOOD,
		BAD
	};

	struct Series
	{
		QString				name;
		std::vector<double>	values;				///< none() where there is nothing
		QString				endLabel;			///< Beside the last point of a line, or after the name if there are several lines
		State				endState = NORMAL;
		int					color = -1;			///< See getColor(): for a series which is not always at the same place. -1: its place
	};

	struct Chart
	{
		Kind				kind = COLUMNS;
		QString				title;
		QStringList			labels;				///< Under the axis, on one or two lines
		QStringList			tips;				///< Tool tip of each label, can be empty
		std::vector<Series>	series;
		QString				unit;				///< After the highest number of the scale: " h"
		bool				bFromZero = true;	///< The scale begins at 0
		int					separator = -1;		///< A vertical line before this label
		double				reference = none();	///< A dashed line at this value, in a chart of lines
		QString				referenceLabel;		///< Above the chart, beside a piece of dashed line

		/// No value at all
		bool isEmpty() const;
	};

	explicit ChartView(QWidget* pParent=nullptr);

	static double none() {return std::numeric_limits<double>::quiet_NaN();}
	static bool isValue(double value) {return !std::isnan(value);}

	/// Fixed order: the same series always has the same color
	static QColor getColor(int series, bool bDark);
	static QColor getStateColor(State state);

	/// From 0 for "nothing" to 4, lighter in the dark theme and darker in the light one
	static QColor getLevelColor(int level, bool bDark);

	void setChart(const Chart& chart);
	const Chart& getChart() const {return _chart;}

	/// @return Index of the label at this place, -1 outside
	int getLabelAt(const QPoint& position) const;

	/// @return Numbers of the scale, the lowest one first, the last one with the unit
	QStringList getTickTexts() const;

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;
	bool event(QEvent* pEvent) override;

private:
	struct Scale
	{
		double	low = 0;
		double	high = 1;
		double	step = 1;
		int		decimals = 0;
	};

	struct LegendItem
	{
		QString	text;
		QRect	rect;		///< With its mark
	};

	Scale getScale() const;
	QString getTickText(const Scale& scale, double value, bool bUnit) const;
	std::vector<LegendItem> getLegend(int width, int top) const;
	int getHeaderHeight(int width) const;
	bool hasReferenceLabel() const;
	int getLabelLineCount() const;
	QRectF getPlotRect() const;
	void updateHeight();

private:
	Chart	_chart;
};
