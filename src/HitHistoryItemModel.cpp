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

#include "HitHistoryItemModel.h"

static QString getZoneName(DrumNote::HitZone zone)
{
	switch (zone)
	{
	case DrumNote::HEAD:
		return QObject::tr("Head");
	case DrumNote::RIM:
		return QObject::tr("Rim");
	case DrumNote::BOW:
		return QObject::tr("Bow");
	case DrumNote::EDGE:
		return QObject::tr("Edge");
	case DrumNote::BELL:
		return QObject::tr("Bell");
	default:
		return QString();
	}
}

HitHistoryItemModel::HitHistoryItemModel(QObject* pParent): QAbstractTableModel(pParent)
{
}

HitHistoryItemModel::~HitHistoryItemModel()
{
}

QVariant HitHistoryItemModel::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (orientation!=Qt::Horizontal || (role!=Qt::DisplayRole && role!=Qt::ToolTipRole))
	{
		return QVariant();
	}

	const bool bName = role==Qt::DisplayRole;
	switch (section)
	{
	case COLUMN_TIME:
		return bName?tr("Time (s)"):QVariant();
	case COLUMN_TRIGGER:
		return bName?tr("Trigger"):QVariant();
	case COLUMN_NOTE:
		return bName?tr("Note"):tr("Midi note received and its hit zone");
	case COLUMN_VELOCITY:
		return bName?tr("Velocity"):tr("Strength of the hit, from 1 to 127");
	case COLUMN_INTERVAL:
		return bName?tr("After (ms)"):tr("Time since the previous kept hit of the same trigger");
	case COLUMN_LEVEL:
		return bName?tr("Level (%)"):tr("Velocity in percentage of the previous kept hit of the same trigger");
	case COLUMN_RESULT:
		return bName?tr("Result"):tr("Kept or ignored with the current settings of the triggers");
	}
	return QVariant();
}

int HitHistoryItemModel::rowCount(const QModelIndex& parent) const
{
	return parent.isValid()?0:static_cast<int>(_rows.size());
}

int HitHistoryItemModel::columnCount(const QModelIndex& parent) const
{
	return parent.isValid()?0:COLUMN_COUNT;
}

QVariant HitHistoryItemModel::data(const QModelIndex& index, int role) const
{
	if (!index.isValid())
	{
		return QVariant();
	}

	const Row& row = _rows[index.row()];
	const bool bKnown = row.result.trigger>=0;
	const bool bIgnored = row.result.result!=HitFilter::KEPT;

	const bool bPrevious = row.hasPrevious();

	switch (role)
	{
	case Qt::DisplayRole:
		{
			switch (index.column())
			{
			case COLUMN_TIME:
				return QString::number(row.hit.time/1000., 'f', 3);
			case COLUMN_TRIGGER:
				return bKnown?row.triggerName:tr("Unknown");
			case COLUMN_NOTE:
				return row.zone==DrumNote::NONE?QString::number(row.hit.note):QString("%1 %2").arg(row.hit.note).arg(getZoneName(row.zone));
			case COLUMN_VELOCITY:
				return row.hit.velocity;
			case COLUMN_INTERVAL:
				return bPrevious?QVariant(row.result.interval):QVariant();
			case COLUMN_LEVEL:
				return bPrevious?QVariant(row.result.level):QVariant();
			case COLUMN_RESULT:
				{
					if (!bKnown)
					{
						return tr("Not assigned to a trigger");
					}

					switch (row.result.result)
					{
					case HitFilter::IGNORED_MINIMUM_VELOCITY:
						return tr("Ignored (minimum velocity)");
					case HitFilter::IGNORED_MASK_TIME:
						return tr("Ignored (mask time)");
					case HitFilter::IGNORED_RETRIG:
						return tr("Ignored (retrig)");
					default:
						return tr("Kept");
					}
				}
			}
			break;
		}
	case Qt::DecorationRole:
		{
			if (index.column()==COLUMN_TRIGGER && bKnown)
			{
				return TriggerItemModel::createColorIcon(row.color);
			}
			break;
		}
	case Qt::ForegroundRole:
		{
			if (bIgnored)
			{
				return QColor(220, 60, 60); // Readable on a light and on a dark theme
			}
			if (!bKnown)
			{
				return QColor(Qt::gray);
			}
			break;
		}
	case Qt::TextAlignmentRole:
		{
			if (index.column()!=COLUMN_TRIGGER && index.column()!=COLUMN_RESULT)
			{
				return static_cast<int>(Qt::AlignCenter);
			}
			break;
		}
	default:
		{
			break;
		}
	}
	return QVariant();
}

void HitHistoryItemModel::update(const HitHistory::List& hits, const TriggerItemModel& triggers, int onlyTrigger)
{
	const Trigger::List& list = triggers.getTriggers();

	beginResetModel();
	_rows.clear();
	_statistics.assign(list.size(), std::make_pair(0, 0));

	HitFilter filter;
	filter.setTriggers(list);
	for (const HitHistory::Hit& hit : hits)
	{
		Row row;
		row.hit = hit;
		row.result = filter.onNoteOn(hit.channel, hit.note, hit.velocity, hit.time);
		row.zone = DrumNote::NONE;
		if (row.result.trigger>=0)
		{
			const Trigger& trigger = list[row.result.trigger];
			row.zone = trigger.inputNotes.findMidiNote(hit.note)->hitZone;
			row.triggerName = trigger.name;
			row.color = triggers.getPadColor(trigger.padType);

			std::pair<int, int>& rStatistics = _statistics[row.result.trigger];
			rStatistics.first += row.result.result==HitFilter::KEPT?0:1;
			++rStatistics.second;
		}

		if (onlyTrigger<0 || onlyTrigger==row.result.trigger)
		{
			_rows.push_back(row);
		}
	}
	endResetModel();
}
