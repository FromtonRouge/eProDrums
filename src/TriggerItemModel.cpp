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

#include "TriggerItemModel.h"
#include "UniqueName.h"

#include <QtCore/QMimeData>
#include <QtGui/QPainter>

#include <boost/archive/xml_iarchive.hpp>
#include <boost/archive/xml_oarchive.hpp>

#include <algorithm>
#include <sstream>

static const char* TRIGGER_MIME_TYPE = "application/x-eprodrums-trigger";

TriggerItemModel::TriggerItemModel(QObject* pParent): QAbstractTableModel(pParent)
{
}

TriggerItemModel::~TriggerItemModel()
{
}

QVariant TriggerItemModel::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (orientation!=Qt::Horizontal || (role!=Qt::DisplayRole && role!=Qt::ToolTipRole))
	{
		return QVariant();
	}

	const bool bName = role==Qt::DisplayRole;
	switch (section)
	{
	case COLUMN_NAME:
		return bName?tr("Trigger"):tr("Physical element of your drum kit: a cymbal, a drum, a pedal...");
	case COLUMN_ELEMENT:
		return bName?tr("Element"):tr("What is really in front of you, for the scores and the exercises: a China or a splash is not a crash.<br>The games only receive the pad");
	case COLUMN_PAD:
		return bName?tr("Pad"):tr("Pad played by this trigger: what the game receives. Several triggers can play the same pad.<br>A trigger can also select the next or the previous slot");
	case COLUMN_NOTES:
		return bName?tr("Input notes"):tr("Midi notes sent by this trigger, usually one per hit zone (head, rimshot, bow, bell...).<br>The zone is beside each note: click on the button to change it");
	case COLUMN_MINIMUM_VELOCITY:
		return bName?tr("Min velocity"):tr("The hits under this velocity are ignored: vibrations of the other drums, foot moving on the pedal...<br>For all the slots.<br>0 = disabled");
	case COLUMN_MASK_TIME:
		return bName?tr("Mask time"):tr("After a hit, <b>all</b> the hits of this trigger are ignored during this time.<br>Removes the very close double hits. Keep it short: a real fast hit is also ignored.<br>0 = disabled");
	case COLUMN_RETRIG_WINDOW:
		return bName?tr("Retrig window"):tr("After a hit, the <b>weak</b> hits of this trigger are ignored during this time (see Retrig level)");
	case COLUMN_RETRIG_LEVEL:
		return bName?tr("Retrig level"):tr("Removes the micro hits that follow a strong hit. A hit is weak if it is under this percentage of the previous hit. The limit decreases to 0 at the end of the retrig window.<br>Example with 40 % and 200 ms, after a hit of 120: 48 at first, 24 after 100 ms, nothing after 200 ms.<br>0 = disabled");
	case COLUMN_IGNORED:
		return bName?tr("Ignored"):tr("Ignored hits / all hits of this trigger in the list below");
	}
	return QVariant();
}

int TriggerItemModel::rowCount(const QModelIndex& parent) const
{
	return parent.isValid()?0:static_cast<int>(_triggers.size());
}

int TriggerItemModel::columnCount(const QModelIndex& parent) const
{
	return parent.isValid()?0:COLUMN_COUNT;
}

Qt::ItemFlags TriggerItemModel::flags(const QModelIndex& index) const
{
	const Qt::ItemFlags result = Qt::ItemIsEnabled|Qt::ItemIsSelectable;
	return index.column()==COLUMN_IGNORED?result:result|Qt::ItemIsEditable;
}

QVariant TriggerItemModel::data(const QModelIndex& index, int role) const
{
	if (!index.isValid())
	{
		return QVariant();
	}

	const Trigger& trigger = _triggers[index.row()];
	switch (role)
	{
	case Qt::DisplayRole:
	case Qt::EditRole:
		{
			switch (index.column())
			{
			case COLUMN_NAME:
				return trigger.name;
			case COLUMN_ELEMENT:
				return static_cast<int>(trigger.element);
			case COLUMN_PAD:
				return static_cast<int>(trigger.padType);
			case COLUMN_MINIMUM_VELOCITY:
				return trigger.minimumVelocity;
			case COLUMN_MASK_TIME:
				return trigger.maskTime;
			case COLUMN_RETRIG_WINDOW:
				return trigger.retrigWindow;
			case COLUMN_RETRIG_LEVEL:
				return trigger.retrigLevel;
			case COLUMN_IGNORED:
				{
					const size_t row = index.row();
					return row<_statistics.size() && _statistics[row].second?QString("%1 / %2").arg(_statistics[row].first).arg(_statistics[row].second):QString();
				}
			}
			break;
		}
	case Qt::DecorationRole:
		{
			if (index.column()==COLUMN_NAME)
			{
				return createColorIcon(getPadColor(trigger.padType));
			}
			break;
		}
	case Qt::TextAlignmentRole:
		{
			if (index.column()==COLUMN_IGNORED)
			{
				return static_cast<int>(Qt::AlignCenter);
			}
			break;
		}
	case Qt::ToolTipRole:
		{
			if (index.column()==COLUMN_PAD)
			{
				return QString("<b>%1</b><br>%2").arg(Pad::getName(trigger.padType).toHtmlEscaped(), Pad::getDescription(trigger.padType).toHtmlEscaped().replace("\n", "<br>"));
			}
			return headerData(index.column(), Qt::Horizontal, role);
		}
	default:
		{
			break;
		}
	}
	return QVariant();
}

bool TriggerItemModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
	if (!index.isValid() || role!=Qt::EditRole)
	{
		return false;
	}

	Trigger& rTrigger = _triggers[index.row()];
	switch (index.column())
	{
	case COLUMN_NAME:
		{
			const QString& name = value.toString().trimmed();
			if (name.isEmpty())
			{
				return false;
			}
			rTrigger.setName(name);
			break;
		}
	case COLUMN_PAD:
		{
			rTrigger.setPadType(static_cast<Pad::Type>(value.toInt()));
			break;
		}
	case COLUMN_ELEMENT:
		{
			rTrigger.element = static_cast<Trigger::Element>(value.toInt());
			break;
		}
	case COLUMN_MINIMUM_VELOCITY:
		{
			rTrigger.minimumVelocity = value.toInt();
			break;
		}
	case COLUMN_MASK_TIME:
		{
			rTrigger.maskTime = value.toInt();
			break;
		}
	case COLUMN_RETRIG_WINDOW:
		{
			rTrigger.retrigWindow = value.toInt();
			break;
		}
	case COLUMN_RETRIG_LEVEL:
		{
			rTrigger.retrigLevel = value.toInt();
			break;
		}
	default:
		{
			return false;
		}
	}

	emitRowsChanged(); // The name of a trigger is also displayed in the conflicts of the other ones
	emit triggersChanged();
	return true;
}

void TriggerItemModel::setCorrection(int row, int maskTime, int retrigWindow, int retrigLevel)
{
	Trigger& rTrigger = _triggers[row];
	rTrigger.maskTime = maskTime;
	rTrigger.retrigWindow = retrigWindow;
	rTrigger.retrigLevel = retrigLevel;
	emitRowsChanged();
	emit triggersChanged();
}

void TriggerItemModel::setMinimumVelocity(int row, int velocity)
{
	setData(index(row, COLUMN_MINIMUM_VELOCITY), velocity);
}

void TriggerItemModel::setTriggers(const Trigger::List& triggers)
{
	beginResetModel();
	_triggers = triggers;
	_statistics.clear();
	endResetModel();
}

void TriggerItemModel::setPads(const DrumKitMidiMap::Description::Pads& pads)
{
	_padColors.clear();
	for (const Pad::MidiDescription& pad : pads)
	{
		_padColors[pad.type] = QColor(pad.color);
	}
	emitRowsChanged();
}

QColor TriggerItemModel::getPadColor(int padType) const
{
	const std::map<int, QColor>::const_iterator it = _padColors.find(padType);
	return it!=_padColors.end()?it->second:QColor(Pad::getDefaultColor(static_cast<Pad::Type>(padType)));
}

void TriggerItemModel::setNotes(int row, const DrumNotes& notes)
{
	_triggers[row].inputNotes = notes;
	emitRowsChanged();
	emit triggersChanged();
}

void TriggerItemModel::clearAllNotes()
{
	for (Trigger& rTrigger : _triggers)
	{
		rTrigger.inputNotes.clearMidiNote();
	}
	emitRowsChanged();
	emit triggersChanged();
}

TriggerItemModel::Conflicts TriggerItemModel::getConflicts(int row) const
{
	Conflicts result;
	const DrumNotes& notes = _triggers[row].inputNotes;
	for (size_t i=0; i<notes.size(); ++i)
	{
		const int note = notes.at(i).midiNote;
		for (int other=0; other<row; ++other)
		{
			const DrumNotes& otherNotes = _triggers[other].inputNotes;
			if (otherNotes.findMidiNote(note)!=otherNotes.endMidiNote())
			{
				result[note] = _triggers[other].name;
				break;
			}
		}
	}
	return result;
}

void TriggerItemModel::setStatistics(const Statistics& statistics)
{
	if (_statistics!=statistics)
	{
		_statistics = statistics;
		if (rowCount())
		{
			emit dataChanged(index(0, COLUMN_IGNORED), index(rowCount()-1, COLUMN_IGNORED));
		}
	}
}

int TriggerItemModel::addTrigger(int row)
{
	return insertTrigger(row, Trigger(tr("New trigger")));
}

int TriggerItemModel::insertTrigger(int row, Trigger trigger)
{
	trigger.name = createUniqueName(trigger.name, [this](const QString& name)
	{
		return std::any_of(_triggers.begin(), _triggers.end(), [&name](const Trigger& other) {return other.name==name;});
	});

	const int newRow = row<0?rowCount():std::min(row+1, rowCount());
	beginInsertRows(QModelIndex(), newRow, newRow);
	_triggers.insert(_triggers.begin()+newRow, trigger);
	_statistics.clear();
	endInsertRows();
	emit triggersChanged();
	return newRow;
}

QStringList TriggerItemModel::mimeTypes() const
{
	return QStringList(TRIGGER_MIME_TYPE);
}

/**
 * @return the first trigger, in the same format as the kit file
 */
QMimeData* TriggerItemModel::mimeData(const QModelIndexList& indexes) const
{
	if (indexes.isEmpty() || !indexes.front().isValid())
	{
		return NULL;
	}

	std::ostringstream oss;
	{
		boost::archive::xml_oarchive oa(oss);
		const Trigger& trigger = _triggers[indexes.front().row()];
		oa << BOOST_SERIALIZATION_NVP(trigger);
	} // The end of the archive is written by the destructor

	QMimeData* pMimeData = new QMimeData;
	pMimeData->setData(TRIGGER_MIME_TYPE, QByteArray::fromStdString(oss.str()));
	return pMimeData;
}

int TriggerItemModel::pasteTrigger(const QMimeData* pMimeData, int row)
{
	if (!pMimeData || !pMimeData->hasFormat(TRIGGER_MIME_TYPE))
	{
		return -1;
	}

	Trigger trigger;
	try
	{
		std::istringstream iss(pMimeData->data(TRIGGER_MIME_TYPE).toStdString());
		boost::archive::xml_iarchive ia(iss);
		ia >> BOOST_SERIALIZATION_NVP(trigger);
	}
	catch (const std::exception&)
	{
		return -1; // Copied from a newer version of eProDrums
	}

	for (const Trigger& other : _triggers)
	{
		for (size_t i=0; i<other.inputNotes.size(); ++i)
		{
			trigger.inputNotes.eraseMidiNote(other.inputNotes.at(i).midiNote);
		}
	}
	return insertTrigger(row, trigger);
}

void TriggerItemModel::moveTrigger(int from, int to)
{
	const int count = rowCount();
	if (from==to || from<0 || to<0 || from>=count || to>=count)
	{
		return;
	}

	// Qt expects the row before which the trigger is inserted
	if (beginMoveRows(QModelIndex(), from, from, QModelIndex(), to>from?to+1:to))
	{
		const Trigger trigger = _triggers[from];
		_triggers.erase(_triggers.begin()+from);
		_triggers.insert(_triggers.begin()+to, trigger);
		_statistics.clear();
		endMoveRows();
		emitRowsChanged();
		emit triggersChanged();
	}
}

QPixmap TriggerItemModel::createColorIcon(const QColor& color)
{
	QPixmap pixmap(12, 12);
	pixmap.fill(color);
	QPainter painter(&pixmap);
	painter.setPen(QColor(128, 128, 128));
	painter.drawRect(0, 0, 11, 11);
	return pixmap;
}

void TriggerItemModel::removeTrigger(int row)
{
	if (row<0 || row>=rowCount())
	{
		return;
	}

	beginRemoveRows(QModelIndex(), row, row);
	_triggers.erase(_triggers.begin()+row);
	_statistics.clear();
	endRemoveRows();
	emitRowsChanged();
	emit triggersChanged();
}

void TriggerItemModel::emitRowsChanged()
{
	if (rowCount())
	{
		emit dataChanged(index(0, 0), index(rowCount()-1, columnCount()-1));
	}
}
