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
#include <QtCore/QString>

/**
 * The drawings of LilyPond contain the texts and the names of its fonts, which are not installed on the computer. The texts are
 * replaced by their outlines: the score looks like the PDF files of LilyPond everywhere, also without LilyPond.
 */
namespace SvgText
{
	/// @return Folder of the fonts given with LilyPond, empty if there is none
	QString findFontDir(const QString& lilypondProgram);

	/// The texts that use another font are not changed. If the fonts are not found, the texts use the ones of the computer
	QByteArray toOutlines(const QByteArray& svg, const QString& fontDir);
}
