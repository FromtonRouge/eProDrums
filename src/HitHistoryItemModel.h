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

#include "HitFilter.h"
#include "HitHistory.h"
#include "TriggerItemModel.h"

#include <QtCore/QAbstractTableModel>

#include <vector>

/**
 * Hits received from the drum kit and what the triggers do with them. The hits are filtered again each time the
 * triggers change, so the effect of a setting is visible without playing.
 */
class HitHistoryItemModel : public QAbstractTableModel
{
	Q_OBJECT

public:
	enum Column
	{
		COLUMN_TIME=0,
		COLUMN_TRIGGER,
		COLUMN_NOTE,
		COLUMN_VELOCITY,
		COLUMN_INTERVAL,
		COLUMN_LEVEL,
		COLUMN_RESULT,
		COLUMN_COUNT
	};

public:
	HitHistoryItemModel(QObject* pParent=NULL);
	virtual ~HitHistoryItemModel();

	virtual QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const;
	virtual int rowCount(const QModelIndex& parent = QModelIndex()) const;
	virtual int columnCount(const QModelIndex& parent = QModelIndex()) const;
	virtual QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const;

	/**
	 * Filter all the hits.
	 * @param onlyTrigger Index of the only trigger to show, -1 to show all the hits
	 */
	void update(const HitHistory::List& hits, const TriggerItemModel& triggers, int onlyTrigger);

	const TriggerItemModel::Statistics& getStatistics() const {return _statistics;}

	struct Row
	{
		/**
		 * @return false if the previous hit is too old to be interesting
		 */
		bool hasPrevious() const {return result.interval>=0 && result.interval<=1000;}

		HitHistory::Hit		hit;
		HitFilter::Hit		result;
		DrumNote::HitZone	zone;
		QString				triggerName;
		QColor				color;
	};
	typedef std::vector<Row> Rows;

	const Rows& getRows() const {return _rows;}

private:
	Rows							_rows;
	TriggerItemModel::Statistics	_statistics;
};
