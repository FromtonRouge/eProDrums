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
#include "HitSearch.h"
#include "HitText.h"
#include "MidiMessage.h"
#include "SongEstimate.h"
#include "SongPlay.h"
#include "SongReport.h"

#include <QtCore/QLocale>
#include <QtCore/QTime>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>

namespace
{
	const QChar ARROW(0x2192);
	const int MAX_VELOCITIES(4);		// In a text
	const int SONG_TIME_BEFORE(15000);	// ms, the song can begin before YARG gives its name
	const int SONG_TIME_AFTER(2000);	// ms, after the last beat of a song without a result
	const int BAR_MARGIN(60);			// ms, a hit which is early is in the next bar
	const int METRONOME_TIMEOUT(10000);	// ms, see TimingStats
	const int SEGMENT_MARGIN(300);		// ms, hits before the first beat

	// Duration displayed in the graph, in ms
	const int MIN_AROUND(500);
	const int MAX_AROUND(2000);
	const int AROUND_RATIO(16);

	QString getDuration(int ms)
	{
		return ms<1000 ? HitSearch::tr("%1 ms").arg(ms) : HitSearch::tr("%1 s").arg(QLocale().toString(std::floor(ms/100.)/10, 'f', 1));
	}

	/// The beats which are compared with the same hits: a song, or the metronome from its start
	struct Segment
	{
		int									begin;	///< In ms
		bool								bMetronome;
		std::vector<MidiSession::Message>	beats;
	};

	std::vector<Segment> createSegments(const MidiSession::List& messages)
	{
		std::vector<Segment> segments;
		bool bNew = true;
		for (const MidiSession::Message& message : messages)
		{
			if (message.status==MidiSession::STATUS_SONG && message.data1!=MidiSession::SONG_RESULT)
			{
				bNew = bNew || !segments.back().bMetronome;
			}
			else if (message.status==MidiSession::STATUS_BEAT)
			{
				const bool bMetronome = message.data2==MidiSession::SOURCE_METRONOME;
				if (!bMetronome && !segments.empty() && segments.back().bMetronome && message.time-segments.back().beats.back().time<METRONOME_TIMEOUT)
				{
					continue; // The metronome is played over the song
				}
				if (bNew || segments.back().bMetronome!=bMetronome || (message.data1&MidiSession::BEAT_START))
				{
					segments.push_back(Segment{message.time-SEGMENT_MARGIN, bMetronome, std::vector<MidiSession::Message>()});
					bNew = false;
				}
				segments.back().beats.push_back(message);
			}
		}
		return segments;
	}
}

HitSearch::Query::Query(Kind kind):
	kind(kind),
	hiHat(ONE_AMONG_OTHERS),
	difference(kind==UNEVEN_HANDS ? 15 : 10),
	time(kind==CLOSE ? 40 : kind==TOGETHER ? 20 : kind==ALONE ? 2000 : kind==OFF_BEAT ? 30 : kind==UNEVEN_HANDS ? 250 : 0),
	minimumVelocity(kind==STRONG ? 127 : 1),
	maximumVelocity(kind==WEAK ? 20 : 127),
	reason(MidiMessage::NOT_IGNORED),
	side(EARLY_AND_LATE),
	error(ALL_ERRORS),
	begin(0),
	end(-1)
{
}

QString HitSearch::getName(int kind)
{
	static const char* const NAMES[] = {QT_TR_NOOP("Close together"), QT_TR_NOOP("Weak"), QT_TR_NOOP("Strong"), QT_TR_NOOP("Removed"), QT_TR_NOOP("Two pads together"), QT_TR_NOOP("Alone"),
		QT_TR_NOOP("Early or late"), QT_TR_NOOP("Error in YARG"), QT_TR_NOOP("Open or closed"), QT_TR_NOOP("False pedal hit"), QT_TR_NOOP("Hole in a run"), QT_TR_NOOP("Uneven hands")};
	return kind>=0 && kind<KIND_COUNT ? tr(NAMES[kind]) : QString();
}

QString HitSearch::getKey(int kind)
{
	static const char* const KEYS[] = {"close_together", "weak", "strong", "removed", "two_pads_together", "alone", "early_or_late", "error_in_yarg", "open_or_closed", "false_pedal_hit", "hole_in_a_run",
		"uneven_hands"};
	return kind>=0 && kind<KIND_COUNT ? KEYS[kind] : QString();
}

QString HitSearch::getTimeText(int ms)
{
	return QTime::fromMSecsSinceStartOfDay(std::max(0, ms)%(24*3600*1000)).toString("h:mm:ss");
}

void HitSearch::clear()
{
	*this = HitSearch();
}

void HitSearch::load(const MidiSession::List& messages, const DrumKitMidiMap& kit, const Slot& slot, const SessionReplay::Settings& settings)
{
	clear();
	_messages = messages;
	_settings = settings;
	DrumKitMidiMap copy(kit);
	const SessionReplay& replay = SessionReplay::create(messages, copy, slot, settings);
	_hits = replay.hits;
	loadHiHat(slot, replay.pedal);
	_triggers = copy.getTriggers();
	for (size_t i=0; i<_triggers.size(); ++i)
	{
		for (size_t note=0; note<_triggers[i].inputNotes.size(); ++note)
		{
			_triggerOfNote.insert(std::make_pair(_triggers[i].inputNotes.at(note).midiNote, i)); // The first one wins, as in HitFilter
		}
	}

	int lastBeat = 0;
	const auto endSong = [this, &lastBeat]()
	{
		if (!_songs.empty() && _songs.back().result<0)
		{
			_songs.back().end = std::max(_songs.back().begin, lastBeat)+SONG_TIME_AFTER;
		}
	};
	for (const MidiSession::Message& message : messages)
	{
		if (message.status==MidiSession::STATUS_SONG && message.data1!=MidiSession::SONG_RESULT)
		{
			endSong();
			if (!_songs.empty())
			{
				_songs.back().end = std::min(_songs.back().end, message.time);
			}
			_songs.push_back(Song{message.text, message.time, message.time, -1});
			_measures.push_back(std::vector<int>());
		}
		else if (message.status==MidiSession::STATUS_SONG && !_songs.empty() && _songs.back().result<0)
		{
			_songs.back().result = _songs.back().end = message.time;
		}
		else if (message.status==MidiSession::STATUS_BEAT && message.data2==MidiSession::SOURCE_YARG && !_songs.empty() && _songs.back().result<0)
		{
			lastBeat = message.time;
			if (MidiSession::getBeatType(message.data1)==MidiSession::BEAT_MEASURE)
			{
				_measures.back().push_back(message.time);
			}
		}
	}
	endSong();
}

bool HitSearch::isKept(int hit) const
{
	return _hits[hit].ignoreReason==MidiMessage::NOT_IGNORED;
}

QString HitSearch::getTrigger(int hit) const
{
	const auto it = _triggerOfNote.find(_hits[hit].note);
	return it!=_triggerOfNote.end() ? _triggers[it->second].name : tr("Note %1").arg(_hits[hit].note);
}

void HitSearch::setPlace(Item& rItem) const
{
	for (size_t i=_songs.size(); i>0; --i)
	{
		const Song& song = _songs[i-1];
		if (rItem.begin>=song.begin)
		{
			if (rItem.begin<=song.end)
			{
				const std::vector<int>& measures = _measures[i-1];
				rItem.song = song.name;
				rItem.bar = int(std::upper_bound(measures.begin(), measures.end(), rItem.begin-_settings.songOffset+BAR_MARGIN)-measures.begin());
			}
			return;
		}
	}
}

HitSearch::Item HitSearch::createItem(const std::vector<int>& hits) const
{
	Item item;
	for (int hit : hits)
	{
		item.hits.push_back(_hits[hit]);
		const int pad = _hits[hit].padType;
		if (pad>=0 && std::find(item.pads.begin(), item.pads.end(), pad)==item.pads.end())
		{
			item.pads.push_back(pad);
		}
	}
	item.begin = item.hits.front().time;
	item.end = item.hits.back().time;
	item.around = hits.size()<2 ? MAX_AROUND : std::max(MIN_AROUND, std::min(MAX_AROUND, AROUND_RATIO*(item.end-item.begin)));
	item.around = std::max(item.around, 2*(item.end-item.begin));
	setPlace(item);
	return item;
}

/// "127 → 30 → 20", and how many there are if they are not all there
QString HitSearch::getVelocities(const SessionReplay::List& hits) const
{
	QStringList velocities;
	for (const SessionReplay::Hit& hit : hits)
	{
		if (velocities.size()<MAX_VELOCITIES)
		{
			velocities << QString::number(hit.velocity);
		}
	}
	const QString text = velocities.join(QString(" %1 ").arg(ARROW));
	const QString duration = hits.back().time==hits.front().time ? tr("same time") : getDuration(hits.back().time-hits.front().time);
	return int(hits.size())>MAX_VELOCITIES ? tr("%1... %2 hits, %3").arg(text).arg(hits.size()).arg(duration) : QString("%1, %2").arg(text, duration);
}

HitSearch::Items HitSearch::find(const Query& query) const
{
	Items items;
	const bool bAll = query.end<query.begin;
	const int begin = bAll ? 0 : query.begin;
	const int end = bAll ? (_hits.empty() ? 0 : std::max(_hits.back().time, _messages.back().time)) : query.end;
	switch (query.kind)
	{
	case CLOSE: findClose(query, begin, end, items); return items;
	case TOGETHER: findTogether(query, begin, end, items); return items;
	case OFF_BEAT: findOffBeat(query, begin, end, items); return items;
	case YARG_ERROR: findErrors(query, begin, end, items); return items;
	case OPEN_CLOSED: findOpenClosed(query, begin, end, items); return items;
	case FALSE_PEDAL: findFalsePedal(query, begin, end, items); return items;
	case HOLE: findHoles(query, begin, end, items); return items;
	case UNEVEN_HANDS: findHands(query, begin, end, items); return items;
	default: break;
	}

	int previous = -1; // Kept hit
	std::map<QString, int> lastOfTrigger;
	for (int i=0; i<int(_hits.size()); ++i)
	{
		const SessionReplay::Hit& hit = _hits[i];
		const bool bKept = isKept(i);
		const int before = previous<0 ? -1 : hit.time-_hits[previous].time;
		const QString trigger = getTrigger(i);
		const auto itLast = lastOfTrigger.find(trigger);
		const int beforeSame = itLast==lastOfTrigger.end() ? -1 : hit.time-itLast->second;
		if (bKept)
		{
			previous = i;
			lastOfTrigger[trigger] = hit.time;
		}
		if (hit.time<begin || hit.time>end || bKept==(query.kind==REMOVED) || (!query.trigger.isEmpty() && trigger!=query.trigger)
			|| hit.velocity<query.minimumVelocity || hit.velocity>query.maximumVelocity || (query.kind==REMOVED && query.reason!=MidiMessage::NOT_IGNORED && hit.ignoreReason!=query.reason))
		{
			continue;
		}
		QString text = tr("velocity %1").arg(hit.velocity);
		int around = MAX_AROUND;
		if (query.kind==REMOVED)
		{
			text += ", "+HitText::getIgnoreReason(hit.ignoreReason);
			const bool bAfter = (hit.ignoreReason==MidiMessage::IGNORED_BECAUSE_MASK_TIME || hit.ignoreReason==MidiMessage::IGNORED_BECAUSE_RETRIG) && beforeSame>=0;
			if (bAfter)
			{
				text += ", "+(beforeSame==0 ? tr("at the same time as the previous one") : tr("%1 after the previous one").arg(getDuration(beforeSame)));
				around = std::max(MIN_AROUND, std::min(MAX_AROUND, AROUND_RATIO*beforeSame));
			}
		}
		else if (query.kind==ALONE)
		{
			int next = i+1;
			while (next<int(_hits.size()) && !isKept(next)) {++next;}
			const int after = next<int(_hits.size()) ? _hits[next].time-hit.time : -1;
			if ((before>=0 && before<query.time) || (after>=0 && after<query.time))
			{
				continue;
			}
			QStringList parts;
			parts << (before<0 ? tr("the first hit") : tr("nothing for %1 before").arg(getDuration(before)));
			parts << (after<0 ? tr("the last hit") : tr("%1 after").arg(getDuration(after)));
			text += ", "+parts.join(", ");
			around = std::max(MAX_AROUND, 2*query.time+1000);
		}
		Item item = createItem(std::vector<int>(1, i));
		item.around = around;
		item.text = query.trigger.isEmpty() ? QString("%1: %2").arg(trigger, text) : text.left(1).toUpper()+text.mid(1);
		items.push_back(item);
	}
	return items;
}

void HitSearch::findClose(const Query& query, int begin, int end, Items& rItems) const
{
	std::map<QString, std::vector<int>> groups;
	const auto finish = [&](const QString& trigger, std::vector<int>& rGroup)
	{
		const bool bFound = rGroup.size()>1 && std::any_of(rGroup.begin()+1, rGroup.end(), [&](int hit)
		{
			return _hits[hit].velocity>=query.minimumVelocity && _hits[hit].velocity<=query.maximumVelocity;
		});
		if (bFound)
		{
			Item item = createItem(rGroup);
			item.text = (query.trigger.isEmpty() ? trigger+": " : QString())+getVelocities(item.hits);
			rItems.push_back(item);
		}
		rGroup.clear();
	};
	for (int i=0; i<int(_hits.size()); ++i)
	{
		const QString trigger = getTrigger(i);
		if (!isKept(i) || _hits[i].time<begin || _hits[i].time>end || (!query.trigger.isEmpty() && trigger!=query.trigger))
		{
			continue;
		}
		std::vector<int>& rGroup = groups[trigger];
		if (!rGroup.empty() && _hits[i].time-_hits[rGroup.back()].time>=query.time)
		{
			finish(trigger, rGroup);
		}
		rGroup.push_back(i);
	}
	for (auto& group : groups)
	{
		finish(group.first, group.second);
	}
	std::stable_sort(rItems.begin(), rItems.end(), [](const Item& a, const Item& b) {return a.begin<b.begin;});
}

void HitSearch::findTogether(const Query& query, int begin, int end, Items& rItems) const
{
	const auto isTrigger = [](const QString& name, const QString& wanted) {return wanted.isEmpty() || name==wanted;};
	std::set<int> last; // Hits of the last result: three pads together are only one result
	for (int i=0; i<int(_hits.size()); ++i)
	{
		if (!isKept(i) || _hits[i].time<begin || _hits[i].time>end)
		{
			continue;
		}
		const QString trigger = getTrigger(i);
		std::vector<int> group(1, i);
		bool bNew = false;
		for (int j=i+1; j<int(_hits.size()) && _hits[j].time-_hits[i].time<query.time; ++j)
		{
			if (!isKept(j) || _hits[j].time>end)
			{
				continue;
			}
			const QString other = getTrigger(j);
			const int velocity = std::min(_hits[i].velocity, _hits[j].velocity);
			if (other!=trigger && velocity>=query.minimumVelocity && velocity<=query.maximumVelocity
				&& ((isTrigger(trigger, query.trigger) && isTrigger(other, query.otherTrigger)) || (isTrigger(other, query.trigger) && isTrigger(trigger, query.otherTrigger))))
			{
				group.push_back(j);
				bNew = bNew || last.count(i)==0 || last.count(j)==0;
			}
		}
		if (!bNew)
		{
			continue;
		}
		last = std::set<int>(group.begin(), group.end());
		Item item = createItem(group);
		QStringList parts;
		for (int hit : group)
		{
			parts << QString("%1 %2").arg(getTrigger(hit)).arg(_hits[hit].velocity);
		}
		parts << (item.begin==item.end ? tr("same time") : getDuration(item.end-item.begin));
		item.text = parts.join(", ");
		rItems.push_back(item);
	}
}

void HitSearch::findOffBeat(const Query& query, int begin, int end, Items& rItems) const
{
	const std::vector<Segment>& segments = createSegments(_messages);
	for (size_t i=0; i<segments.size(); ++i)
	{
		TimingStats timing;
		timing.setMetronomeOffset(_settings.metronomeDelay);
		timing.setSongOffset(_settings.songOffset);
		for (const MidiSession::Message& beat : segments[i].beats)
		{
			timing.addBeat(beat.time, beat.data1, beat.data2);
		}
		std::vector<int> hits;
		for (int hit=0; hit<int(_hits.size()); ++hit)
		{
			if (isKept(hit) && _hits[hit].time>=segments[i].begin && (i+1==segments.size() || _hits[hit].time<segments[i+1].begin))
			{
				hits.push_back(hit);
				timing.addHit(_hits[hit].time, _hits[hit].padType);
			}
		}
		for (const TimingStats::Difference& found : timing.getDifferences())
		{
			const int hit = hits[found.rank];
			const int difference = int(std::lround(found.value));
			const QString trigger = getTrigger(hit);
			if (_hits[hit].time<begin || _hits[hit].time>end || std::abs(difference)<query.time || (query.side==EARLY && difference>0) || (query.side==LATE && difference<0)
				|| (!query.trigger.isEmpty() && trigger!=query.trigger) || _hits[hit].velocity<query.minimumVelocity || _hits[hit].velocity>query.maximumVelocity)
			{
				continue;
			}
			Item item = createItem(std::vector<int>(1, hit));
			item.text = (query.trigger.isEmpty() ? trigger+": " : QString())+(difference>0 ? tr("%1 ms late") : tr("%1 ms early")).arg(std::abs(difference))+(found.bBetween ? " ("+tr("between two notes")+")" : QString())+", "+tr("velocity %1").arg(_hits[hit].velocity);
			rItems.push_back(item);
		}
	}
}

bool HitSearch::addErrors(const SessionAdvisor::Song& song)
{
	const SongEstimate::List& sent = SongEstimate::getSent(_hits, song.begin-SONG_TIME_BEFORE, song.end);
	const SongPlay& play = SongPlay::compute(song.chart, song.track, song.player);
	SongEstimate estimate;
	if (song.player.hits.empty() || !play.isExact(song.player) || !estimate.match(song.player.hits, sent, song.begin))
	{
		return false;
	}
	SongReport names;
	names.mode = song.mode;
	const auto getBar = [&song](double time) {return int(std::floor(song.chart.getMeasure(std::max(0., time)+0.001)))+1;};
	std::map<int, std::vector<int>> pads; // Of eProDrums, for each pad of YARG
	for (const Trigger& trigger : _triggers)
	{
		std::vector<int>& rPads = pads[estimate.getPad(trigger.padType)];
		if (std::find(rPads.begin(), rPads.end(), int(trigger.padType))==rPads.end())
		{
			rPads.push_back(trigger.padType);
		}
	}
	for (const SongPlay::Note& note : play.notes)
	{
		if (note.state==SongPlay::MISSED)
		{
			_errors.push_back(YargError{estimate.getSessionTime(note.time), -1, names.getPadName(note.pad), pads.count(note.pad)>0 ? pads[note.pad] : std::vector<int>(), getBar(note.time)});
		}
	}
	for (const SongPlay::ExtraHit& extra : play.extraHits)
	{
		const SongEstimate::Sent* pSent = estimate.findSent(extra.time, extra.pad);
		int hit = -1;
		for (size_t i=0; pSent && i<_hits.size() && hit<0; ++i)
		{
			hit = _hits[i].time==pSent->time && _hits[i].note==pSent->note && _hits[i].velocity==pSent->velocity ? int(i) : -1;
		}
		if (hit>=0) // Otherwise the settings have changed since: this hit is not sent anymore
		{
			_errors.push_back(YargError{_hits[hit].time, hit, names.getPadName(extra.pad), std::vector<int>(), getBar(extra.time+BAR_MARGIN/1000.0)});
		}
	}
	std::stable_sort(_errors.begin(), _errors.end(), [](const YargError& a, const YargError& b) {return a.time<b.time;});
	return true;
}

void HitSearch::findErrors(const Query& query, int begin, int end, Items& rItems) const
{
	int padType = Pad::UNKNOWN;
	for (const Trigger& trigger : _triggers)
	{
		padType = trigger.name==query.trigger ? int(trigger.padType) : padType;
	}
	for (const YargError& error : _errors)
	{
		const bool bMissed = error.hit<0;
		const bool bTrigger = query.trigger.isEmpty() || (bMissed ? std::find(error.pads.begin(), error.pads.end(), padType)!=error.pads.end() : getTrigger(error.hit)==query.trigger);
		if (error.time<begin || error.time>end || !bTrigger || query.error==(bMissed ? EXTRA_HITS : MISSED_NOTES))
		{
			continue;
		}
		Item item;
		if (bMissed)
		{
			item.begin = item.end = error.time;
			item.pads = error.pads;
			item.text = tr("Missed note: %1").arg(error.pad);
			setPlace(item);
		}
		else
		{
			item = createItem(std::vector<int>(1, error.hit));
			item.text = tr("Extra hit: %1, velocity %2").arg(getTrigger(error.hit)).arg(_hits[error.hit].velocity);
		}
		item.bar = error.bar;
		rItems.push_back(item);
	}
}

HitSearch::Items HitSearch::find(const SessionAdvisor::Suggestion& suggestion) const
{
	const QString kind = suggestion.id.section(':', 0, 0);
	const QString trigger = suggestion.id.contains(':') ? suggestion.id.section(':', 1) : QString();
	const bool bDouble = kind=="double_hits";
	Items items;
	std::vector<int> times = suggestion.times;
	std::sort(times.begin(), times.end());
	for (size_t i=0; i<times.size(); ++i)
	{
		if (!items.empty() && times[i]<=items.back().end)
		{
			continue; // Already with the previous one
		}
		// All the hits received from the trigger: what the suggestion removes can be already removed
		std::vector<int> hits;
		const int first = int(std::lower_bound(_hits.begin(), _hits.end(), times[i], [](const SessionReplay::Hit& hit, int time) {return hit.time<time;})-_hits.begin());
		for (int hit=first; hit<int(_hits.size()) && (_hits[hit].time==times[i] || (bDouble && !hits.empty() && _hits[hit].time-_hits[hits.back()].time<Query(CLOSE).time)); ++hit)
		{
			if (trigger.isEmpty() || getTrigger(hit)==trigger)
			{
				hits.push_back(hit);
			}
		}
		for (int hit=first-1; bDouble && !hits.empty() && hit>=0 && _hits[hits.front()].time-_hits[hit].time<Query(CLOSE).time; --hit)
		{
			if (getTrigger(hit)==trigger)
			{
				hits.insert(hits.begin(), hit);
			}
		}
		if (hits.empty())
		{
			Item item; // A freeze, for example: there is not always a hit
			item.begin = item.end = times[i];
			item.text = suggestion.title;
			setPlace(item);
			items.push_back(item);
			continue;
		}
		Item item = createItem(hits);
		if (hits.size()>1 && !trigger.isEmpty())
		{
			item.text = getVelocities(item.hits);
		}
		else
		{
			QStringList parts;
			for (int hit : hits)
			{
				parts << (trigger.isEmpty() ? QString("%1 %2").arg(getTrigger(hit)).arg(_hits[hit].velocity) : tr("Velocity %1").arg(_hits[hit].velocity));
			}
			item.text = QStringList(parts.mid(0, MAX_VELOCITIES)).join(", ")+(parts.size()>MAX_VELOCITIES ? tr("... %1 hits").arg(parts.size()) : QString());
		}
		items.push_back(item);
	}
	return items;
}
