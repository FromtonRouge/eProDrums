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

#include <cstddef>
#include <sqlite3.h>

/// Small tools for the databases
namespace Sqlite
{
	/// Prepared request, the values are bound in the order of the calls
	class Statement
	{
	public:
		Statement(sqlite3* pDatabase, const char* pSql): _pStatement(nullptr), _index(0), _result(sqlite3_prepare_v2(pDatabase, pSql, -1, &_pStatement, nullptr)) {}
		~Statement() {sqlite3_finalize(_pStatement);}

		Statement& operator<<(int value) {return bind(sqlite3_bind_int(_pStatement, ++_index, value));}
		Statement& operator<<(qint64 value) {return bind(sqlite3_bind_int64(_pStatement, ++_index, value));}
		Statement& operator<<(double value) {return bind(sqlite3_bind_double(_pStatement, ++_index, value));}
		Statement& operator<<(const QString& value)
		{
			const QByteArray& data = value.toUtf8();
			return bind(sqlite3_bind_text(_pStatement, ++_index, data.constData(), int(data.size()), SQLITE_TRANSIENT));
		}
		Statement& operator<<(const QByteArray& value) {return bind(sqlite3_bind_blob(_pStatement, ++_index, value.constData(), int(value.size()), SQLITE_TRANSIENT));}
		Statement& operator<<(std::nullptr_t) {return bind(sqlite3_bind_null(_pStatement, ++_index));}

		/// @return true if there is a row
		bool next()
		{
			if (_result==SQLITE_OK || _result==SQLITE_ROW)
			{
				_result = sqlite3_step(_pStatement);
			}
			return _result==SQLITE_ROW;
		}

		/// The request changes the database: all its values are used
		bool execute()
		{
			next();
			const bool bDone = _result==SQLITE_DONE;
			sqlite3_reset(_pStatement);
			_index = 0;
			_result = bDone ? SQLITE_OK : _result;
			return bDone;
		}

		int toInt(int column) const {return sqlite3_column_int(_pStatement, column);}
		qint64 toInt64(int column) const {return sqlite3_column_int64(_pStatement, column);}
		double toDouble(int column) const {return sqlite3_column_double(_pStatement, column);}
		QString toText(int column) const
		{
			const char* pText = reinterpret_cast<const char*>(sqlite3_column_text(_pStatement, column));
			return QString::fromUtf8(pText, sqlite3_column_bytes(_pStatement, column));
		}

		QByteArray toData(int column) const
		{
			const char* pData = reinterpret_cast<const char*>(sqlite3_column_blob(_pStatement, column));
			return QByteArray(pData, sqlite3_column_bytes(_pStatement, column));
		}
		bool isNull(int column) const {return sqlite3_column_type(_pStatement, column)==SQLITE_NULL;}

		/// @return false if the request can not be used, for example without one of the columns
		bool isValid() const {return _pStatement!=nullptr;}

	private:
		Statement(const Statement&);
		Statement& operator=(const Statement&);

		Statement& bind(int result)
		{
			_result = _result==SQLITE_OK ? result : _result;
			return *this;
		}

	private:
		sqlite3_stmt*	_pStatement;
		int				_index;
		int				_result;
	};

	inline bool execute(sqlite3* pDatabase, const char* pSql) {return sqlite3_exec(pDatabase, pSql, nullptr, nullptr, nullptr)==SQLITE_OK;}

	/// Nothing is written if commit() is not called
	class Transaction
	{
	public:
		Transaction(sqlite3* pDatabase): _pDatabase(pDatabase), _bStarted(execute(pDatabase, "BEGIN IMMEDIATE")) {}
		~Transaction()
		{
			if (_bStarted)
			{
				execute(_pDatabase, "ROLLBACK");
			}
		}

		bool isStarted() const {return _bStarted;}
		bool commit()
		{
			const bool bDone = execute(_pDatabase, "COMMIT");
			_bStarted = !bDone;
			return bDone;
		}

	private:
		sqlite3*	_pDatabase;
		bool		_bStarted;
	};
}
