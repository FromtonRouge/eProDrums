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

#include "UniqueName.h"

#include <QtCore/QRegularExpression>

QString createUniqueName(const QString& baseName, const std::function<bool (const QString&)>& exists)
{
	if (!exists(baseName))
	{
		return baseName;
	}

	// Continue the numbering of an already numbered name
	QString prefix = baseName;
	int number = 0;
	const QRegularExpressionMatch& match = QRegularExpression("^(.+)_(\\d{1,6})$").match(baseName);
	if (match.hasMatch())
	{
		prefix = match.captured(1);
		number = match.captured(2).toInt();
	}

	QString newName;
	do
	{
		newName = QString("%1_%2").arg(prefix).arg(++number);
	}
	while (exists(newName));
	return newName;
}
