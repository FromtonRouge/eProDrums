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

#include <qwt_scale_draw.h>

#include <QtGui/QColor>

#include <vector>

/**
 * Names of the lanes on the left of the graph, instead of the values.
 */
class LaneScaleDraw : public QwtScaleDraw
{
public:
	struct Label
	{
		QString	name;
		QColor	color;

		bool operator==(const Label& other) const {return name==other.name && color==other.color;}
	};
	typedef std::vector<Label> Labels;

public:
	/// @param selected Lane moved with the mouse, -1 if there is none
	explicit LaneScaleDraw(const Labels& labels, int selected=-1);

	/// Vertical zone of a lane. The zone over the first lane is for the measures and the songs.
	/// @param yMap Map of the canvas or of the scale
	/// @param lane -1 for the zone over the first lane
	static QwtInterval getZone(const QwtScaleMap& yMap, int lane, int count);

	double extent(const QFont& font) const override;
	void draw(QPainter* pPainter, const QPalette& palette) const override;

private:
	Labels _labels;
	int _selected;
};
