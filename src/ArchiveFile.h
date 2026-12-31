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

#include <boost/archive/xml_iarchive.hpp>
#include <boost/archive/xml_oarchive.hpp>
#include <boost/serialization/nvp.hpp>

#include <QtCore/QFile>
#include <QtCore/QObject>
#include <QtCore/QSaveFile>
#include <QtCore/QString>

#include <sstream>

/**
 * The files of the slots (.epd) and of the pads (.kit). The paths have all the characters of the system.
 */
namespace ArchiveFile
{
	/**
	 * @param name Same one in read() and write()
	 * @return Error message, empty if the file is written. After an error the previous file has not changed
	 */
	template<class T> QString write(const QString& path, const char* name, const T& object)
	{
		try
		{
			std::ostringstream stream;
			{
				boost::archive::xml_oarchive archive(stream);
				archive << boost::serialization::make_nvp(name, object);
			} // The end of the archive is written by the destructor
			const QByteArray& content = QByteArray::fromStdString(stream.str());

			QSaveFile file(path);
			file.setDirectWriteFallback(true); // In a folder where a file can be replaced but not created
			if (!file.open(QIODevice::WriteOnly|QIODevice::Text))
			{
				return QObject::tr("This file can't be written");
			}
			return file.write(content)==content.size() && file.commit() ? QString() : QObject::tr("The file is not complete, the disk may be full");
		}
		catch (const std::exception& e)
		{
			return e.what();
		}
	}

	/// @return Error message, empty if the object is read. It must not be used after an error
	template<class T> QString read(const QString& path, const char* name, T& rObject)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
		{
			return QObject::tr("This file can't be read");
		}
		try
		{
			std::istringstream stream(file.readAll().toStdString());
			boost::archive::xml_iarchive archive(stream);
			archive >> boost::serialization::make_nvp(name, rObject);
		}
		catch (const std::exception& e)
		{
			return QObject::tr("This file is damaged, or it was saved by a newer version of eProDrums (%1)").arg(e.what());
		}
		return QString();
	}
}
