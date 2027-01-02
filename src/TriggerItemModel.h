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

#include "DrumKitMidiMap.h"

#include <QtCore/QAbstractTableModel>
#include <QtCore/QString>
#include <QtGui/QColor>
#include <QtGui/QPixmap>

#include <map>
#include <utility>
#include <vector>

/**
 * Triggers of the drum kit.
 */
class TriggerItemModel : public QAbstractTableModel
{
	Q_OBJECT

public:
	enum Column
	{
		COLUMN_NAME=0,
		COLUMN_ELEMENT,
		COLUMN_PAD,
		COLUMN_NOTES,
		COLUMN_MINIMUM_VELOCITY,
		COLUMN_MASK_TIME,
		COLUMN_RETRIG_WINDOW,
		COLUMN_RETRIG_LEVEL,
		COLUMN_IGNORED,
		COLUMN_COUNT
	};

	typedef std::map<int, QString> Conflicts;				///< Note -> name of the trigger that already uses it
	typedef std::vector<std::pair<int, int> > Statistics;	///< Ignored hits and all hits of each trigger

signals:
	void triggersChanged();

public:
	TriggerItemModel(QObject* pParent=NULL);
	virtual ~TriggerItemModel();

	virtual QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const;
	virtual int rowCount(const QModelIndex& parent = QModelIndex()) const;
	virtual int columnCount(const QModelIndex& parent = QModelIndex()) const;
	virtual Qt::ItemFlags flags(const QModelIndex& index) const;
	virtual QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const;
	virtual bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole);
	virtual QStringList mimeTypes() const;
	virtual QMimeData* mimeData(const QModelIndexList& indexes) const;

	const Trigger::List& getTriggers() const {return _triggers;}

	/**
	 * Replace all the triggers, triggersChanged() is not emitted.
	 */
	void setTriggers(const Trigger::List& triggers);

	/**
	 * Update the colors of the pads.
	 */
	void setPads(const DrumKitMidiMap::Description::Pads& pads);
	QColor getPadColor(int padType) const;

	/**
	 * @return colored square with a border, visible on any background
	 */
	static QPixmap createColorIcon(const QColor& color);

	void setNotes(int row, const DrumNotes& notes);

	/// Correction of the double hits
	void setCorrection(int row, int maskTime, int retrigWindow, int retrigLevel);
	void setMinimumVelocity(int row, int velocity);
	void clearAllNotes();
	Conflicts getConflicts(int row) const;
	void setStatistics(const Statistics& statistics);

	/**
	 * Add a trigger below the given row.
	 * @return row of the new trigger
	 */
	int addTrigger(int row);
	void removeTrigger(int row);

	/**
	 * Insert a copied trigger below the given row. The notes already used by another trigger are not pasted.
	 * @return row of the new trigger, -1 if the data can't be read
	 */
	int pasteTrigger(const QMimeData* pMimeData, int row);
	void moveTrigger(int from, int to);

private:
	void emitRowsChanged();
	int insertTrigger(int row, Trigger trigger);

private:
	Trigger::List			_triggers;
	std::map<int, QColor>	_padColors;
	Statistics				_statistics;
};
