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
#include "SettingsProposal.h"

#include <algorithm>

namespace
{
	/// Values tried for a setting of the hi-hat
	struct Range
	{
		const char* key;
		const char* enabledKey;	///< Empty: always used
		int minimum;
		int maximum;
		int step;
	};

	const Range RANGES[] =
	{
		{"hihat.secured_position", "", 0, 90, 3},
		{"hihat.position.threshold", "hihat.position.enabled", 6, 126, 4},
		{"hihat.position.delay", "hihat.position.enabled", 0, 60, 10},
		{"hihat.speed.open", "hihat.speed.enabled", 20, 1000, 70},
		{"hihat.speed.close", "hihat.speed.enabled", -1000, -20, 70}
	};
	const int ROUND_COUNT(2);
}

SettingsProposal SettingsProposal::create(const Slot::Ptr& pSlot, const QJsonObject& values, QString& rError)
{
	SettingsProposal proposal;
	proposal.pSlot = pSlot;
	rError.clear();
	const SlotParameter::List& parameters = SlotParameter::getAll(*pSlot);
	for (QJsonObject::const_iterator it=values.begin(); it!=values.end(); ++it)
	{
		const SlotParameter* pParameter = SlotParameter::find(parameters, it.key());
		AnyProperty::Value value;
		const QString& error = pParameter ? pParameter->convert(it.value(), value) : QObject::tr("The setting %1 does not exist.").arg(it.key());
		if (!error.isEmpty())
		{
			rError += (rError.isEmpty() ? "" : "\n")+error;
			continue;
		}
		const QJsonValue& before = pParameter->getValue();
		if (before!=it.value() && pParameter->getText(before).compare(pParameter->getText(it.value()), Qt::CaseInsensitive)!=0)
		{
			proposal.changes.push_back(Change{pParameter->key, pParameter->label, before, it.value()});
		}
	}
	return proposal;
}

QStringList SettingsProposal::getLines() const
{
	QStringList lines;
	const SlotParameter::List& parameters = SlotParameter::getAll(*pSlot);
	for (const Change& change : changes)
	{
		if (const SlotParameter* pParameter = SlotParameter::find(parameters, change.key))
		{
			lines << QString("%1: %2 &rarr; <b>%3</b>").arg(change.label.toHtmlEscaped(), pParameter->getText(change.before).toHtmlEscaped(), pParameter->getText(change.after).toHtmlEscaped());
		}
	}
	return lines;
}

QString SettingsProposal::getText() const
{
	QString text = "<p>"+getLines().join("<br>")+"</p>";
	if (rightBefore>0 || rightAfter>0) // Nothing to say if nobody has played
	{
		text += "<p>"+QObject::tr("With the hits of the exercise: %1 right notes instead of %2, of %3.").arg(rightAfter).arg(rightBefore).arg(count)+"</p>";
	}
	return text+"<p>"+QObject::tr("Slot: %1").arg(pSlot->getName().toHtmlEscaped())+"</p>";
}

Slot::Ptr SettingsProposal::createSlot() const
{
	const Slot::Ptr pCopy(new Slot(*pSlot));
	const SlotParameter::List& parameters = SlotParameter::getAll(*pCopy);
	for (const Change& change : changes)
	{
		const SlotParameter* pParameter = SlotParameter::find(parameters, change.key);
		AnyProperty::Value value;
		if (pParameter && pParameter->convert(change.after, value).isEmpty())
		{
			pParameter->pProperty->setValue(value);
		}
	}
	return pCopy;
}

void SettingsProposal::compare(const ExerciseTake& take, DrumKitMidiMap& rKit, int buffer)
{
	count = 0;
	if (!take.isEmpty())
	{
		const ScoreMatcher::Stats& before = take.compare(take.play(rKit, *pSlot, buffer)).all;
		count = before.count;
		rightBefore = before.right;
		rightAfter = take.compare(take.play(rKit, *createSlot(), buffer)).all.right;
	}
}

SettingsProposal SettingsProposal::findHiHat(const ExerciseTake& take, DrumKitMidiMap& rKit, const Slot::Ptr& pSlot, int buffer)
{
	SettingsProposal proposal = findHiHat(pSlot, [&](const Slot& slot) {return take.compare(take.play(rKit, slot, buffer)).all.right;});
	proposal.count = take.compare(take.play(rKit, *pSlot, buffer)).all.count;
	return proposal;
}

SettingsProposal SettingsProposal::findHiHat(const Slot::Ptr& pSlot, const std::function<int(const Slot&)>& getSlotRight)
{
	const Slot::Ptr pCopy(new Slot(*pSlot));
	const SlotParameter::List& parameters = SlotParameter::getAll(*pCopy);
	const auto getRight = [&]() {return getSlotRight(*pCopy);};
	const auto isUsed = [&parameters](const Range& range)
	{
		return *range.enabledKey=='\0' || SlotParameter::find(parameters, range.enabledKey)->getValue().toBool();
	};

	const int start = getRight();
	int best = start;
	for (int i=0; i<ROUND_COUNT; ++i)
	{
		const int previousBest = best;
		for (const Range& range : RANGES)
		{
			if (!isUsed(range))
			{
				continue;
			}
			const AnyProperty::Ptr& pProperty = SlotParameter::find(parameters, range.key)->pProperty;
			const int current = boost::any_cast<int>(pProperty->getValue());
			std::vector<std::pair<int, int>> results; // Value, right notes
			int maximum = 0;
			for (int value=range.minimum; value<=range.maximum; value+=range.step)
			{
				pProperty->setValue(value);
				results.push_back(std::make_pair(value, getRight()));
				maximum = std::max(maximum, results.back().second);
			}
			if (maximum<=best) // The value of the user is as good as the other ones
			{
				pProperty->setValue(current);
				continue;
			}

			// The middle of the longest zone with the best result: the next time the foot will not do exactly the same thing
			size_t bestBegin = 0, bestLength = 0;
			for (size_t begin=0; begin<results.size();)
			{
				size_t end = begin;
				while (end<results.size() && results[end].second==maximum) {++end;}
				if (end-begin>bestLength)
				{
					bestBegin = begin;
					bestLength = end-begin;
				}
				begin = end+1;
			}
			pProperty->setValue(results[bestBegin+(bestLength-1)/2].first);
			best = maximum;
		}
		if (best==previousBest)
		{
			break;
		}
	}

	QJsonObject values;
	if (best>start)
	{
		for (const Range& range : RANGES)
		{
			values[range.key] = SlotParameter::find(parameters, range.key)->getValue();
		}
	}
	QString error;
	SettingsProposal proposal = create(pSlot, values, error);
	proposal.rightBefore = start;
	proposal.rightAfter = best;
	return proposal;
}
