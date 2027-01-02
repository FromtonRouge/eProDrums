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

#include "SongPreview.h"
#include "ColumnFlow.h"
#include "PatternView.h"
#include "SongCards.h"
#include "PatternsWidget.h"
#include "Songs.h"

#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <cmath>

namespace
{
	const int COVER_SIZE = 110;
	const int MAX_PATTERNS = 4;
}

SongPreview::SongPreview(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_pContent(nullptr)
{
	_pFlow = new ColumnFlow(this);
	layout()->setContentsMargins(0, 0, 0, 0);
	QVBoxLayout* pLayoutSong = _pFlow->getLayout();
	QHBoxLayout* pLayoutTop = new QHBoxLayout();
	const auto createLabel = [this](const char* szName, QBoxLayout* pLayout)
	{
		QLabel* pLabel = new QLabel(this);
		pLabel->setObjectName(szName);
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setWordWrap(true);
		pLayout->addWidget(pLabel);
		return pLabel;
	};
	_pLabelCover = new QLabel(this);
	_pLabelCover->setObjectName("labelPreviewCover");
	pLayoutTop->addWidget(_pLabelCover, 0, Qt::AlignTop);
	QVBoxLayout* pLayoutTexts = new QVBoxLayout();
	_pLabelTitle = createLabel("labelPreviewTitle", pLayoutTexts);
	QFont font = _pLabelTitle->font();
	font.setBold(true);
	font.setPointSizeF(font.pointSizeF()*1.3);
	_pLabelTitle->setFont(font);
	_pLabelInfo = createLabel("labelPreviewInfo", pLayoutTexts);
	QPushButton* pButtonScore = new QPushButton(tr("Full Score"), this);
	pButtonScore->setObjectName("buttonPreviewScore");
	pButtonScore->setToolTip(tr("Writes all the drums of the song: its parts, its tempo, and the repeats. The score is added to My Scores, in the folder My Songs"));
	connect(pButtonScore, &QPushButton::clicked, this, [this]() {emit _pSongs->signalScore(_songId);});
	pLayoutTexts->addWidget(pButtonScore, 0, Qt::AlignLeft);
	pLayoutTexts->addStretch(1);
	pLayoutTop->addLayout(pLayoutTexts, 1);
	pLayoutSong->addLayout(pLayoutTop);
	_pLabelEstimate = createLabel("labelPreviewEstimate", pLayoutSong);
	pLayoutSong->addStretch(1);
	connect(&_pSongs->getCovers(), &SongCovers::signalLoaded, this, &SongPreview::updateCover);
	connect(_pSongs, &Songs::signalChanged, this, &SongPreview::updateSong);
}

void SongPreview::setSong(const QString& songId)
{
	_songId = songId;
	updateSong();
}

void SongPreview::updateCover()
{
	const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(_songId);
	const double ratio = devicePixelRatioF();
	QPixmap cover = _pSongs->getCovers().get(pSong ? pSong->path : QString(), int(std::lround(COVER_SIZE*ratio)));
	cover.setDevicePixelRatio(ratio);
	_pLabelCover->setPixmap(cover);
	_pLabelCover->setVisible(!cover.isNull());
}

void SongPreview::updateSong()
{
	_pFlow->reset();
	if (_pContent)
	{
		_pFlow->getLayout()->removeWidget(_pContent);
		_pContent->hide();
		_pContent->deleteLater();
		_pContent = nullptr;
	}
	const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(_songId);
	if (!pSong)
	{
		return;
	}
	updateCover();
	_pLabelTitle->setText(pSong->artist.isEmpty() ? pSong->title : pSong->title+"\n"+pSong->artist);
	QStringList texts;
	const auto add = [&texts](bool bKnown, const QString& text)
	{
		if (bKnown)
		{
			texts << text;
		}
	};
	const int seconds = qRound(pSong->length);
	add(!pSong->style.isEmpty(), pSong->style);
	add(pSong->tempo>0, tr("%1 bpm").arg(qRound(pSong->tempo)));
	add(seconds>0, QString("%1:%2").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0')));
	add(pSong->drums>=0, tr("drums %1 of 6").arg(pSong->drums));
	add(!pSong->year.isEmpty(), pSong->year);
	if (_infoPath!=pSong->path)
	{
		// Not all in the history: read again only for another song
		_infoPath = pSong->path;
		_info = SongInfo::read(pSong->path, false);
	}
	QString charter = _info.getCharter(pSong->eliteNotes>0); // As the full score
	charter = charter.isEmpty() ? pSong->charter : charter;
	add(!charter.isEmpty(), tr("charter: %1").arg(charter));
	const QString album = _info.album.simplified();
	_pLabelInfo->setText((album.isEmpty() ? QString() : album+"\n")+texts.join(", "));

	const SongAnalysis::Profile& profile = _pSongs->getProfile();
	SongAnalysis::Song song;
	song.pSong = pSong;
	profile.estimate(song);
	_pLabelEstimate->setText(song.bEstimate ? tr("Not played yet. You should play %1 in Expert, with what you miss in your other songs.").arg(SongCards::getEstimateText(song.estimate))
		: pSong->beats.rows.empty() ? tr("Not played yet. The notes of this song can not be read.")
		: !profile.isValid() ? tr("Not played yet. Play %1 songs in YARG, and eProDrums will tell how this one should go.").arg(int(SongAnalysis::Profile::MIN_SONGS))
		: tr("Not played yet. It has too many patterns that you have never played to tell how it should go."));

	std::vector<std::pair<int, const SongAnalysis::WeakPattern*>> patterns;
	for (const SongAnalysis::WeakPattern& pattern : profile.getPatterns())
	{
		const int count = SongAnalysis::count(*pSong, pattern.family);
		if (count>0 && patterns.size()<size_t(MAX_PATTERNS))
		{
			patterns.push_back({count, &pattern});
		}
	}
	if (patterns.empty())
	{
		return;
	}
	_pContent = new QWidget(this);
	QVBoxLayout* pLayoutContent = new QVBoxLayout(_pContent);
	pLayoutContent->setContentsMargins(0, 8, 0, 0);
	QLabel* pLabelTitle = new QLabel(tr("To work on before"), _pContent);
	QFont font = pLabelTitle->font();
	font.setBold(true);
	pLabelTitle->setFont(font);
	pLayoutContent->addWidget(pLabelTitle);
	for (const auto& item : patterns)
	{
		const SongAnalysis::WeakPattern& pattern = *item.second;
		QWidget* pRow = new QWidget(_pContent);
		pRow->setObjectName("previewPattern");
		QHBoxLayout* pLayout = new QHBoxLayout(pRow);
		pLayout->setContentsMargins(0, 2, 0, 2);
		PatternView* pView = new PatternView(pRow);
		pView->setPattern(pattern.pattern, pattern.note);
		pLayout->addWidget(pView);
		QLabel* pLabel = new QLabel(tr("%1\n%2 times in this song").arg(pattern.getName()).arg(item.first), pRow);
		pLabel->setTextFormat(Qt::PlainText);
		pLabel->setWordWrap(true);
		pLayout->addWidget(pLabel, 1);
		pLayout->addLayout(PatternsWidget::createButtons(_pSongs, pattern.family, "PreviewPattern", pRow));
		pLayoutContent->addWidget(pRow);
	}
	QVBoxLayout* pLayoutSong = _pFlow->getLayout();
	delete pLayoutSong->takeAt(pLayoutSong->count()-1); // The stretch stays at the end
	_pFlow->addBreak();
	pLayoutSong->addWidget(_pContent);
	pLayoutSong->addStretch(1);
	_pContent->show();
}
