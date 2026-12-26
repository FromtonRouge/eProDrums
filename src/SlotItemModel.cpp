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

#include "SlotItemModel.h"
#include "Settings.h"
#include "HiHatPedalElement.h"
#include "CmdRemoveSlots.h"
#include "CmdMoveSlot.h"

#include <QtCore/QRegularExpression>

#include <algorithm>
#include <sstream>

static const char* SLOT_MIME_TYPE = "application/x-eprodrums-slot";

SlotItemModel::SlotItemModel(Settings* pSettings, Slot::List* pSlots, QObject* pParent)
	: AbstractItemModel(pParent)
	, _pSettings(pSettings)
	, _pSlots(pSlots)
{
	_pSettings->signalKitDefined.connect(boost::bind(&SlotItemModel::onDrumKitChanged, this, _1, _2));
}

SlotItemModel::~SlotItemModel()
{
}

void SlotItemModel::setSlots(Slot::List* pSlots)
{
	beginResetModel();
	_pSlots = pSlots;
	endResetModel();
	_pSettings->reloadDrumKitMidiMap();
}

Qt::ItemFlags SlotItemModel::flags(const QModelIndex& index) const
{
	if (index.isValid())
	{
		return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemNeverHasChildren;
	}
	return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

int SlotItemModel::rowCount(const QModelIndex&) const
{
	if (_pSlots)
	{
		return _pSlots->size();
	}
	return 0;
}

QModelIndex SlotItemModel::index(int row, int column, const QModelIndex& ) const
{
	if (_pSlots && row < static_cast<int>(_pSlots->size()))
	{
		return createIndex(row, column, row);
	}
	return QModelIndex();
}

QModelIndex SlotItemModel::parent(const QModelIndex&) const
{
	return QModelIndex();
}

QVariant SlotItemModel::data(const QModelIndex& index, int role) const
{
	QVariant result;
	if (!_pSlots)
	{
		return result;
	}

	const Slot::Ptr& pSlot = _pSlots->at(index.row());
	if (!pSlot)
	{
		return result;
	}

	switch (role)
	{
	case Qt::EditRole:
	case Qt::DisplayRole:
		{
			result = pSlot->getName();
			break;
		}
	case SLOT_ROLE:
		{
			result.setValue(pSlot);
			break;
		}
	default:
		{
			break;
		}
	}

	return result;
}

void SlotItemModel::setDataNoUndo(const QModelIndex& index, const QVariant& variant, int role)
{
	Slot::Ptr& pSlot = _pSlots->at(index.row());

	switch (role)
	{
	case Qt::EditRole: // Edit only the name
		{
			pSlot->setName(variant.toString());
			emit dataChanged(index, index, QVector<int>(1, role));
			break;
		}
	case SLOT_ROLE:
		{
			pSlot = variant.value<Slot::Ptr>();
			emit dataChanged(index, index, QVector<int>(1, role));
			break;
		}
	default:
		{
			break;
		}
	}
}

void SlotItemModel::clear()
{
	beginResetModel();
	if (_pSlots)
	{
		_pSlots->clear();
	}
	endResetModel();
}

void SlotItemModel::insertRowsNoUndo(int row, int count, const QModelIndex& parent)
{
	if (!_pSlots)
	{
		return;
	}

	beginInsertRows(parent, row, row+count-1);

	for (int i=0; i<count; ++i)
	{
		_pSlots->insert(_pSlots->begin()+row+i, Slot::Ptr());
	}

	endInsertRows();
}

/**
 * Add a default slot at the end of the list.
 * @return index of the new slot
 */
QModelIndex SlotItemModel::addSlot()
{
	QModelIndex newIndex;
	if (_pSlots) 
	{
		// Get a new slot name first
		QString szSlotName("default");
		if (rowCount())
		{
			szSlotName = createNewSlotName();
		}

		beginUndoMacro(tr("1 slot added"));
		if (insertRow(rowCount()))
		{
			newIndex = index(rowCount()-1, 0);

			QVariant variant;
			variant.setValue(createSlot(szSlotName));
			setData(newIndex, variant, SLOT_ROLE);

			_pSettings->reloadDrumKitMidiMap();
		}
		endUndoMacro();
	}
	return newIndex;
}

QStringList SlotItemModel::mimeTypes() const
{
	return QStringList(SLOT_MIME_TYPE);
}

/**
 * @return the first slot, in the same format as the configuration file
 */
QMimeData* SlotItemModel::mimeData(const QModelIndexList& indexes) const
{
	const Slot::Ptr& pSlot = indexes.isEmpty()?Slot::Ptr():indexes.front().data(SLOT_ROLE).value<Slot::Ptr>();
	if (!pSlot)
	{
		return NULL;
	}

	std::ostringstream oss;
	{
		boost::archive::xml_oarchive oa(oss);
		const Slot& slot = *pSlot;
		oa << BOOST_SERIALIZATION_NVP(slot);
	} // The end of the archive is written by the destructor

	QMimeData* pMimeData = new QMimeData;
	pMimeData->setData(SLOT_MIME_TYPE, QByteArray::fromStdString(oss.str()));
	return pMimeData;
}

/**
 * Insert a copied slot at the given row.
 * @return index of the new slot, invalid if the data can't be read
 */
QModelIndex SlotItemModel::pasteSlot(const QMimeData* pMimeData, int row)
{
	if (!_pSlots || !pMimeData || !pMimeData->hasFormat(SLOT_MIME_TYPE))
	{
		return QModelIndex();
	}

	const Slot::Ptr pSlot(new Slot());
	try
	{
		std::istringstream iss(pMimeData->data(SLOT_MIME_TYPE).toStdString());
		boost::archive::xml_iarchive ia(iss);
		Slot& slot = *pSlot;
		ia >> BOOST_SERIALIZATION_NVP(slot);
	}
	catch (const std::exception&)
	{
		return QModelIndex(); // Copied from a newer version of eProDrums
	}
	pSlot->setName(createNewSlotName(pSlot->getName()));

	// The colors and the input notes are not saved with the slot, they come from the kit
	pSlot->onDrumKitLoaded(_pSettings->getDrumKitMidiMap(), boost::filesystem::path());

	QModelIndex newIndex;
	beginUndoMacro(tr("1 slot pasted"));
	if (insertRow(row))
	{
		newIndex = index(row, 0);

		QVariant variant;
		variant.setValue(pSlot);
		setData(newIndex, variant, SLOT_ROLE);
	}
	endUndoMacro();
	return newIndex;
}

void SlotItemModel::moveSlot(int from, int to)
{
	const int count = rowCount();
	if (from==to || from<0 || to<0 || from>=count || to>=count)
	{
		return;
	}

	if (QUndoStack* pUndoStack = getUndoStack())
	{
		pUndoStack->push(new CmdMoveSlot(this, from, to));
	}
	else
	{
		moveSlotNoUndo(from, to);
	}
}

void SlotItemModel::moveSlotNoUndo(int from, int to)
{
	// Qt expects the row before which the slot is inserted
	if (beginMoveRows(QModelIndex(), from, from, QModelIndex(), to>from?to+1:to))
	{
		const Slot::Ptr pSlot = _pSlots->at(from);
		_pSlots->erase(_pSlots->begin()+from);
		_pSlots->insert(_pSlots->begin()+to, pSlot);
		endMoveRows();
	}
}

void SlotItemModel::removeRowsNoUndo(int row, int count, const QModelIndex& parent)
{
	if (!_pSlots)
	{
		return;
	}

	beginRemoveRows(parent, row, row+count-1);

	_pSlots->erase(_pSlots->begin()+row, _pSlots->begin()+row+count);

	endRemoveRows();
}

void SlotItemModel::removeSlot(const Slot::Ptr& pSlot)
{
	if (_pSlots)
	{
		Slot::List::const_iterator it = std::find(_pSlots->begin(), _pSlots->end(), pSlot);
		if (it!=_pSlots->end())
		{
			int row = it-_pSlots->begin();
			removeRow(row);
		}
	}
}

void SlotItemModel::onDrumKitChanged(DrumKitMidiMap* pDrumKit, const boost::filesystem::path& path)
{
	if (_pSlots)
	{
		std::for_each(_pSlots->begin(), _pSlots->end(), boost::bind(&Slot::onDrumKitLoaded, _1, pDrumKit, path));
	}
}

/**
 * @return the given name if it is free, otherwise the same name with the next free number (name, name_1, name_2...)
 */
QString SlotItemModel::createNewSlotName(const QString& szBaseName) const
{
	const auto exists = [this](const QString& szName)
	{
		return std::any_of(_pSlots->begin(), _pSlots->end(), [&szName](const Slot::Ptr& pSlot) {return pSlot && pSlot->getName()==szName;});
	};

	if (!exists(szBaseName))
	{
		return szBaseName;
	}

	// Continue the numbering of an already numbered name
	QString szPrefix = szBaseName;
	int number = 0;
	const QRegularExpressionMatch& match = QRegularExpression("^(.+)_(\\d{1,6})$").match(szBaseName);
	if (match.hasMatch())
	{
		szPrefix = match.captured(1);
		number = match.captured(2).toInt();
	}

	QString szNewName;
	do
	{
		szNewName = QString("%1_%2").arg(szPrefix).arg(++number);
	}
	while (exists(szNewName));
	return szNewName;
}

Slot::Ptr SlotItemModel::createSlot(const QString& szSlotName)
{
	Slot::Ptr pDefaultSlot(new Slot());
	pDefaultSlot->setName(szSlotName);

	// Snare
	const Pad::Ptr& pElSnare = Pad::Ptr(new Pad(Pad::SNARE, Pad::NOTE_SNARE));
	pElSnare->typeFlam->set(Pad::TOM1);
	pDefaultSlot->getPads().push_back(pElSnare);

	// Hi Hat
	const Pad::Ptr& pElHihat = Pad::Ptr(new Pad(Pad::HIHAT, Pad::NOTE_HIHAT)); 
	pElHihat->typeFlam->set(Pad::SNARE);
	pDefaultSlot->getPads().push_back(pElHihat);

	// Hi Hat Pedal
	const HiHatPedalElement::Ptr& pElHihatPedal = HiHatPedalElement::Ptr(new HiHatPedalElement());
	pDefaultSlot->getPads().push_back(pElHihatPedal);

	const Pad::Ptr& pElTom1 = Pad::Ptr(new Pad(Pad::TOM1, Pad::NOTE_TOM1)); 
	pElTom1->typeFlam->set(Pad::TOM2);
	pDefaultSlot->getPads().push_back(pElTom1);

	const Pad::Ptr& pElTom2 = Pad::Ptr(new Pad(Pad::TOM2, Pad::NOTE_TOM2)); 
	pElTom2->typeFlam->set(Pad::TOM3);
	pDefaultSlot->getPads().push_back(pElTom2);

	const Pad::Ptr& pElTom3 = Pad::Ptr(new Pad(Pad::TOM3, Pad::NOTE_TOM3)); 
	pElTom3->typeFlam->set(Pad::TOM2);
	pDefaultSlot->getPads().push_back(pElTom3);

	const Pad::Ptr& pElCrash1 = Pad::Ptr(new Pad(Pad::LEFT_CHAMELEON_CRASH, Pad::NOTE_LEFT_CHAMELEON_CRASH)); 
	pElCrash1->typeFlam->set(Pad::RIDE);
	pDefaultSlot->getPads().push_back(pElCrash1);

	const Pad::Ptr& pElCrash2 = Pad::Ptr(new Pad(Pad::RIGHT_CRASH, Pad::NOTE_RIGHT_CRASH)); 
	pElCrash2->typeFlam->set(Pad::RIDE);
	pDefaultSlot->getPads().push_back(pElCrash2);

	const Pad::Ptr& pElRide = Pad::Ptr(new Pad(Pad::RIDE, Pad::NOTE_RIDE)); 
	pElRide->typeFlam->set(Pad::RIGHT_CRASH);
	pDefaultSlot->getPads().push_back(pElRide);

	const Pad::Ptr& pElBassDrum = Pad::Ptr(new Pad(Pad::BASS_DRUM, Pad::NOTE_BASS_DRUM)); 
	pDefaultSlot->getPads().push_back(pElBassDrum);

	pDefaultSlot->updatePads();

	return pDefaultSlot;
}

UndoCommand* SlotItemModel::createUndoRemoveRows(int row, int count, const QModelIndex& parent)
{
	return new CmdRemoveSlots(this, row, count, parent);
}
