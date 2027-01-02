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
#include "SongEstimate.h"

#include "MidiMessage.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <tuple>

namespace
{
	const int MIN_VOTES(8);
	const int VOTE_WIDTH(10);			// ms on each side: YARG dates the hits with an error of 10 ms
	const int TOLERANCE(12);			// ms between a hit of YARG and its hit of the session
	const int WIDE_TOLERANCE(20);		// The same on the right pad
	const int MAX_FAILURES(6);			// In a row, before the offset is searched again: the song was paused
	const int TIME_BEFORE(15000);		// ms, the song can begin before YARG gives its name
	const int TIME_AFTER(90000);
	const int MIN_MATCHED_PERCENT(95);
	const double OFFSET_SMOOTHING(0.1);	// The two clocks do not have exactly the same speed

	int toMs(double time) {return int(std::lround(1000*time));}
}

SongEstimate::List SongEstimate::getSent(const SessionReplay::List& hits, int begin, int end)
{
	List sent;
	for (const SessionReplay::Hit& hit : hits)
	{
		if (hit.time>=begin && hit.time<=end && hit.ignoreReason==MidiMessage::NOT_IGNORED && hit.sentPadType>=0)
		{
			sent.push_back(Sent{hit.time, hit.note, hit.velocity, hit.sentPadType, hit.padType});
		}
	}
	return sent;
}

bool SongEstimate::vote(size_t first, int minimum, int maximum, int& rOffset) const
{
	if (maximum<minimum)
	{
		return false;
	}
	std::vector<int> votes(size_t(maximum-minimum)+1, 0);
	std::vector<int> counts(votes.size(), 0);
	const size_t last = std::min(_hits.size(), first+size_t(_voteHits));
	for (size_t i=first; i<last; ++i)
	{
		const int time = toMs(_hits[i].time);
		const int velocity = int(std::lround(127*_hits[i].velocity));
		auto it = std::lower_bound(_sent.begin(), _sent.end(), time+minimum, [](const Sent& sent, int value) {return sent.time<value;});
		for (; it!=_sent.end() && it->time-time<=maximum; ++it)
		{
			votes[size_t(it->time-time-minimum)] += it->velocity==velocity ? 1+_velocityVotes : 1;
			++counts[size_t(it->time-time-minimum)];
		}
	}
	int best = 0;
	int bestCount = 0;
	for (int i=0; i<int(votes.size()); ++i)
	{
		int sum = 0;
		int count = 0;
		int moment = 0;
		for (int j=std::max(0, i-VOTE_WIDTH); j<=std::min(int(votes.size())-1, i+VOTE_WIDTH); ++j)
		{
			sum += votes[size_t(j)];
			count += counts[size_t(j)];
			moment += votes[size_t(j)]*(j-i);
		}
		if (sum>best)
		{
			best = sum;
			bestCount = count;
			rOffset = minimum+i+int(std::lround(double(moment)/sum));
		}
	}
	return bestCount>=std::min(MIN_VOTES, int(last-first));
}

/**
 * In a regular rhythm many offsets look right, and the velocities say which one is the good one. But if the song was paused near its beginning,
 * they can choose the offset after the pause, except with less hits: the best of these ways is kept.
 */
bool SongEstimate::match(const std::vector<YargReplay::Hit>& hits, const List& sent, int songTime)
{
	bool bMatched = false;
	SongEstimate best;
	for (const std::pair<int, int>& way : {std::make_pair(120, 0), std::make_pair(120, 3), std::make_pair(30, 3)})
	{
		SongEstimate estimate;
		estimate._voteHits = way.first;
		estimate._velocityVotes = way.second;
		const bool bOk = estimate.tryMatch(hits, sent, songTime);
		if (best._voteHits==0 || estimate._matchedCount>best._matchedCount)
		{
			best = estimate;
			bMatched = bOk;
		}
	}
	*this = best;
	return bMatched;
}

bool SongEstimate::tryMatch(const std::vector<YargReplay::Hit>& hits, const List& sent, int songTime)
{
	_hits = hits;
	_sent = sent;
	_matches.assign(sent.size(), -1);
	_offsets.assign(sent.size(), 0);
	_used.assign(hits.size(), false);
	_pads.clear();
	_matchedCount = 0;
	if (hits.empty() || sent.empty())
	{
		return false;
	}

	int offset = 0;
	if (!vote(0, songTime-TIME_BEFORE, songTime+TIME_AFTER, offset))
	{
		return false;
	}
	double current = offset;
	int failures = 0;
	size_t searched = 0;	// Hit from which the offset was searched again
	size_t next = 0;		// First hit of the session which is still free
	std::map<std::pair<int, int>, int> pairs; // Sent pad and pad of YARG
	std::vector<int> times(hits.size(), 0); // Of the hits of YARG, in the session
	for (size_t i=0; i<hits.size(); ++i)
	{
		const int time = toMs(hits[i].time)+int(std::lround(current));
		times[i] = time;
		while (next<sent.size() && sent[next].time<time-TOLERANCE)
		{
			++next;
		}
		// Two pads hit together have the same time: the one with the same velocity first
		int found = -1;
		const int velocity = int(std::lround(127*hits[i].velocity));
		for (size_t j=next; j<sent.size() && sent[j].time<=time+TOLERANCE; ++j)
		{
			if (_matches[j]>=0)
			{
				continue;
			}
			const auto getRank = [&](size_t index) {return std::make_tuple(sent[index].velocity!=velocity, std::abs(sent[index].time-time));};
			if (found<0 || getRank(j)<getRank(size_t(found)))
			{
				found = int(j);
			}
		}
		if (found>=0)
		{
			_matches[size_t(found)] = int(i);
			_offsets[size_t(found)] = sent[size_t(found)].time-toMs(hits[i].time);
			_used[i] = true;
			++_matchedCount;
			++pairs[std::make_pair(sent[size_t(found)].pad, hits[i].pad)];
			current += OFFSET_SMOOTHING*(_offsets[size_t(found)]-current);
			failures = 0;
		}
		else if (++failures>=MAX_FAILURES && i+1>=searched+MAX_FAILURES)
		{
			// The song was paused, or restarted: the next hits have another offset
			const size_t first = i+1-size_t(failures);
			int other = 0;
			if (first>=searched && vote(first, int(std::lround(current))-TOLERANCE, songTime+TIME_AFTER+toMs(hits.back().time), other) && std::abs(other-int(std::lround(current)))>TOLERANCE)
			{
				current = other;
				searched = first+1;
				i = first-1; // These hits again
				failures = 0;
			}
			else
			{
				searched = i+1;
			}
		}
	}

	// The pad of YARG of each pad sent: the one which was received the most often
	std::map<int, int> counts;
	for (const auto& pair : pairs)
	{
		int& rCount = counts[pair.first.first];
		if (pair.second>rCount)
		{
			rCount = pair.second;
			_pads[pair.first.first] = pair.first.second;
		}
	}

	// Again, now that the pads are known: the surest pairs first, then what is left. A hit is not taken by its neighbour
	_matches.assign(sent.size(), -1);
	_offsets.assign(sent.size(), 0);
	_used.assign(hits.size(), false);
	_matchedCount = 0;
	for (int pass=0; pass<3; ++pass)
	{
		const int tolerance = pass<2 ? WIDE_TOLERANCE : TOLERANCE;
		for (size_t i=0; i<hits.size(); ++i)
		{
			if (_used[i])
			{
				continue;
			}
			const int velocity = int(std::lround(127*hits[i].velocity));
			int found = -1;
			auto it = std::lower_bound(sent.begin(), sent.end(), times[i]-tolerance, [](const Sent& hit, int value) {return hit.time<value;});
			for (; it!=sent.end() && it->time<=times[i]+tolerance; ++it)
			{
				const int j = int(it-sent.begin());
				const bool bPossible = pass==2 || (getPad(it->pad)==hits[i].pad && (pass==1 || it->velocity==velocity));
				if (_matches[size_t(j)]<0 && bPossible && (found<0 || std::abs(it->time-times[i])<std::abs(sent[size_t(found)].time-times[i])))
				{
					found = j;
				}
			}
			if (found>=0)
			{
				_matches[size_t(found)] = int(i);
				_offsets[size_t(found)] = sent[size_t(found)].time-toMs(hits[i].time);
				_used[i] = true;
				++_matchedCount;
			}
		}
	}
	return 100*_matchedCount>=MIN_MATCHED_PERCENT*int(hits.size());
}

int SongEstimate::getPad(int sentPad) const
{
	const auto it = _pads.find(sentPad);
	return it==_pads.end() ? -1 : it->second;
}

/// Offset of the nearest hit which has its hit of YARG
int SongEstimate::getOffset(int time) const
{
	int best = 0;
	int distance = -1;
	const auto it = std::lower_bound(_sent.begin(), _sent.end(), time, [](const Sent& sent, int value) {return sent.time<value;});
	const int start = int(it-_sent.begin());
	for (int direction : {-1, 1})
	{
		for (int i=direction<0 ? start-1 : start; i>=0 && i<int(_sent.size()); i+=direction)
		{
			if (_matches[size_t(i)]>=0)
			{
				if (distance<0 || std::abs(_sent[size_t(i)].time-time)<distance)
				{
					distance = std::abs(_sent[size_t(i)].time-time);
					best = _offsets[size_t(i)];
				}
				break;
			}
		}
	}
	return best;
}

int SongEstimate::getSessionTime(double songTime) const
{
	// The offset changes slowly: the one of the nearest hit of YARG
	int best = 0;
	double distance = -1;
	for (size_t i=0; i<_sent.size(); ++i)
	{
		if (_matches[i]>=0 && (distance<0 || std::abs(_hits[size_t(_matches[i])].time-songTime)<distance))
		{
			distance = std::abs(_hits[size_t(_matches[i])].time-songTime);
			best = _offsets[i];
		}
	}
	return toMs(songTime)+best;
}

const SongEstimate::Sent* SongEstimate::findSent(double songTime, int pad) const
{
	for (size_t i=0; i<_sent.size(); ++i)
	{
		if (_matches[i]>=0 && _hits[size_t(_matches[i])].pad==pad && _hits[size_t(_matches[i])].time==songTime)
		{
			return &_sent[i];
		}
	}
	return nullptr;
}

std::vector<YargReplay::Hit> SongEstimate::convert(const List& sent, int* pUnknownCount) const
{
	typedef std::tuple<int, int, int> Key;
	std::multimap<Key, size_t> before;
	for (size_t i=0; i<_sent.size(); ++i)
	{
		before.insert(std::make_pair(Key(_sent[i].time, _sent[i].note, _sent[i].velocity), i));
	}

	// What YARG has received from somewhere else stays. The order of YARG is kept for the hits at the same time
	std::vector<std::pair<YargReplay::Hit, size_t>> hits;
	for (size_t i=0; i<_hits.size(); ++i)
	{
		if (!_used[i])
		{
			hits.push_back(std::make_pair(_hits[i], i));
		}
	}
	int unknown = 0;
	for (const Sent& hit : sent)
	{
		const auto it = before.find(Key(hit.time, hit.note, hit.velocity));
		if (it!=before.end() && _sent[it->second].pad==hit.pad)
		{
			// The same hit as during the song: exactly what YARG has received, or nothing if YARG has not received it
			if (_matches[it->second]>=0)
			{
				hits.push_back(std::make_pair(_hits[size_t(_matches[it->second])], size_t(_matches[it->second])));
			}
			before.erase(it);
			continue;
		}
		if (it!=before.end())
		{
			before.erase(it);
		}
		const int pad = getPad(hit.pad);
		if (pad<0)
		{
			++unknown;
			continue;
		}
		hits.push_back(std::make_pair(YargReplay::Hit{(hit.time-getOffset(hit.time))/1000.0, pad, hit.velocity/127.0}, _hits.size()));
	}
	std::stable_sort(hits.begin(), hits.end(), [](const std::pair<YargReplay::Hit, size_t>& a, const std::pair<YargReplay::Hit, size_t>& b)
	{
		return a.first.time!=b.first.time ? a.first.time<b.first.time : a.second<b.second;
	});
	if (pUnknownCount)
	{
		*pUnknownCount = unknown;
	}
	std::vector<YargReplay::Hit> result;
	for (const std::pair<YargReplay::Hit, size_t>& hit : hits)
	{
		result.push_back(hit.first);
	}
	return result;
}
