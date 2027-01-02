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

#include "YargCareerNewWidget.h"

#include "GroupFrame.h"
#include "Songs.h"
#include "YargCareerParts.h"

#include <QtCore/QEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QVBoxLayout>

using namespace YargCareerParts;

namespace
{
	const int TEXT_MARGIN = 24; // Under the name, and not under the circle

	/// A choice with its settings. All of it can be clicked
	class ThemeCard : public QWidget
	{
	public:
		ThemeCard(const QString& name, QWidget* pParent):QWidget(pParent), pRadio(new QRadioButton(name, this))
		{
			QFont bold = pRadio->font();
			bold.setBold(true);
			pRadio->setFont(bold);
			connect(pRadio, &QRadioButton::toggled, this, [this]() {update();});
		}

		QRadioButton* const pRadio;

	protected:
		void mousePressEvent(QMouseEvent*) override
		{
			if (pRadio->isEnabled()) {pRadio->click();}
		}

		void paintEvent(QPaintEvent*) override
		{
			const QColor highlight = palette().color(QPalette::Highlight);
			QColor fill = pRadio->isChecked() ? highlight : palette().color(QPalette::WindowText);
			fill.setAlphaF(pRadio->isChecked() ? 0.16f : 0.03f);
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setBrush(fill);
			painter.setPen(pRadio->isChecked() ? highlight : palette().color(QPalette::Mid));
			painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 5, 5);
		}
	};
}

YargCareerNewWidget::YargCareerNewWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_pKinds(new QButtonGroup(this))
{
	setObjectName("careerNew");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QVBoxLayout* pLayoutFrame = GroupFrame::add(pLayout, "frameNewCareer", tr("New career for YARG"), 1);
	pLayoutFrame->addWidget(createLabel(tr("What is it made with? Everything can be changed after."), this, false, true));
	QScrollArea* pScroll = new QScrollArea(this);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	pScroll->viewport()->setAutoFillBackground(false);
	pLayoutFrame->addWidget(pScroll, 1);
	QWidget* pContent = new QWidget(pScroll);
	QVBoxLayout* pLayoutContent = new QVBoxLayout(pContent);
	pLayoutContent->setContentsMargins(0, 0, 4, 0);

	addCard(pLayoutContent, YargTheme::ALL, tr("All my songs"), tr("Every style, from the easiest to the hardest"));
	QHBoxLayout* pLayoutYears = addCard(pLayoutContent, YargTheme::YEARS, tr("Through the years"), tr("One tier for each decade, from the oldest to today. In each tier, the easiest song is the first one."));
	pLayoutYears->addWidget(createLabel(tr("From"), pContent));
	_pComboFirst = addCombo(pLayoutYears, YargTheme::YEARS, "comboFirstYears", tr("First years"));
	pLayoutYears->addWidget(createLabel(tr("to"), pContent));
	_pComboLast = addCombo(pLayoutYears, YargTheme::YEARS, "comboLastYears", tr("Last years"));
	_pLabelYears = createLabel(QString(), pContent, false, true);
	_pLabelYears->setObjectName("labelThemeYears");
	_pLabelYears->setWordWrap(true);
	pLayoutYears->addWidget(_pLabelYears, 1);
	for (QComboBox* pCombo : {_pComboFirst, _pComboLast}) {connect(pCombo, &QComboBox::currentIndexChanged, this, &YargCareerNewWidget::updateYears);}
	_pComboStyle = addCombo(addCard(pLayoutContent, YargTheme::STYLE, tr("A style"), tr("From the easiest to the hardest in this style")), YargTheme::STYLE, "comboThemeStyle", tr("Style"));
	_pComboArtist = addCombo(addCard(pLayoutContent, YargTheme::ARTIST, tr("An artist"), tr("The ones who have %1 songs or more in your library").arg(int(YargTheme::MIN_ARTIST_SONGS))), YargTheme::ARTIST, "comboThemeArtist", tr("Artist"));
	_pComboSetlist = addCombo(addCard(pLayoutContent, YargTheme::SETLIST, tr("One of my setlists"), tr("The same songs, in tiers from the easiest to the hardest")), YargTheme::SETLIST, "comboThemeSetlist", tr("Setlist"));
	pLayoutContent->addStretch(1);
	pScroll->setWidget(pContent);
	pContent->setAutoFillBackground(false); // Set by the area
	_pKinds->button(YargTheme::ALL)->setChecked(true);

	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	pLayoutFrame->addLayout(pLayoutButtons);
	pLayoutButtons->addStretch(1);
	_pButtonCreate = new QPushButton(tr("Create the Career"), this);
	_pButtonCreate->setObjectName("buttonCreateCareer");
	connect(_pButtonCreate, &QPushButton::clicked, this, &YargCareerNewWidget::signalAccepted);
	pLayoutButtons->addWidget(_pButtonCreate);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtonCancel->setObjectName("buttonCancelCareer");
	connect(pButtonCancel, &QPushButton::clicked, this, &YargCareerNewWidget::signalCancelled);
	pLayoutButtons->addWidget(pButtonCancel);
}

QHBoxLayout* YargCareerNewWidget::addCard(QVBoxLayout* pLayout, int kind, const QString& name, const QString& text)
{
	ThemeCard* pCard = new ThemeCard(name, pLayout->parentWidget());
	pCard->pRadio->setObjectName("radioTheme"+QString::number(kind));
	_pKinds->addButton(pCard->pRadio, kind);
	QVBoxLayout* pLayoutCard = new QVBoxLayout(pCard);
	pLayoutCard->setContentsMargins(12, 9, 12, 9);
	pLayoutCard->addWidget(pCard->pRadio);
	QLabel* pLabel = createLabel(text, pCard, false, true);
	pLabel->setWordWrap(true);
	pLabel->setContentsMargins(TEXT_MARGIN, 0, 0, 0);
	pLayoutCard->addWidget(pLabel);
	QHBoxLayout* pLayoutSettings = new QHBoxLayout();
	pLayoutSettings->setContentsMargins(TEXT_MARGIN, 0, 0, 0);
	pLayoutCard->addLayout(pLayoutSettings);
	pLayout->addWidget(pCard);
	return pLayoutSettings;
}

QComboBox* YargCareerNewWidget::addCombo(QHBoxLayout* pLayout, int kind, const char* szName, const QString& text)
{
	QComboBox* pCombo = new QComboBox(_pKinds->button(kind)->parentWidget());
	pCombo->setObjectName(szName);
	pCombo->setAccessibleName(text);
	pCombo->setMaxVisibleItems(20);
	pCombo->setFocusPolicy(Qt::StrongFocus); // The mouse wheel only changes the clicked one
	pCombo->installEventFilter(this);
	// Its choice is the one that the user wants
	connect(pCombo, &QComboBox::activated, this, [this, kind]() {_pKinds->button(kind)->setChecked(true);});
	pLayout->addWidget(pCombo);
	if (kind!=YargTheme::YEARS) {pLayout->addStretch(1);}
	return pCombo;
}

bool YargCareerNewWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	const QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void YargCareerNewWidget::updateChoices()
{
	const YargCareerChooser chooser = _pSongs->getYargCareers().createChooser(YargCareer::Criteria(), false);
	_years = chooser.getYears();
	const auto fill = [](QComboBox* pCombo, const std::vector<std::pair<QString, QString>>& items)
	{
		const QString old = pCombo->currentData().toString();
		const QSignalBlocker blocker(pCombo);
		pCombo->clear();
		for (const auto& item : items) {pCombo->addItem(item.first, item.second);}
		pCombo->setCurrentIndex(std::max(0, pCombo->findData(old)));
	};
	const auto enable = [this](int kind, bool bEnabled)
	{
		QAbstractButton* pRadio = _pKinds->button(kind);
		pRadio->parentWidget()->setEnabled(bEnabled);
		if (!bEnabled && pRadio->isChecked()) {_pKinds->button(YargTheme::ALL)->setChecked(true);}
	};

	std::vector<std::pair<QString, QString>> decades;
	const int first = _years.empty() ? 0 : _years.begin()->first/YargTheme::DECADE;
	const int last = _years.empty() ? -1 : _years.rbegin()->first/YargTheme::DECADE;
	for (int decade=first; decade<=last; ++decade) {decades.push_back({tr("%1s").arg(decade*YargTheme::DECADE), QString::number(decade*YargTheme::DECADE)});}
	const bool bNew = _pComboFirst->count()==0;
	fill(_pComboFirst, decades);
	fill(_pComboLast, decades);
	if (bNew && !decades.empty())
	{
		// The ones which have enough songs for a tier
		const int MIN_SONGS = YargCareer().songCount;
		std::map<int, int> counts;
		for (const auto& item : _years) {counts[item.first/YargTheme::DECADE-first] += item.second;}
		std::vector<int> full;
		for (const auto& item : counts)
		{
			if (item.second>=MIN_SONGS) {full.push_back(item.first);}
		}
		const QSignalBlocker blockerFirst(_pComboFirst);
		const QSignalBlocker blockerLast(_pComboLast);
		_pComboFirst->setCurrentIndex(full.empty() ? 0 : std::max(full.front(), full.back()-YargCareer::MAX_TIERS+1));
		_pComboLast->setCurrentIndex(full.empty() ? _pComboLast->count()-1 : full.back());
	}
	enable(YargTheme::YEARS, !decades.empty());

	std::vector<std::pair<QString, QString>> styles;
	for (const QString& style : _pSongs->getYargCareers().getStyles()) {styles.push_back({style, style});}
	fill(_pComboStyle, styles);
	enable(YargTheme::STYLE, !styles.empty());

	std::vector<std::pair<QString, QString>> artists;
	for (const auto& artist : chooser.getArtists(YargTheme::MIN_ARTIST_SONGS)) {artists.push_back({tr("%1, %2 songs").arg(artist.first).arg(artist.second), artist.first});}
	fill(_pComboArtist, artists);
	enable(YargTheme::ARTIST, !artists.empty());

	std::vector<std::pair<QString, QString>> setlists;
	for (const SongHistory::Setlist& setlist : _pSongs->getHistory().getSetlists())
	{
		if (!setlist.items.empty()) {setlists.push_back({QString("%1, %2").arg(setlist.name, getSongsText(int(setlist.items.size()))), setlist.id});}
	}
	fill(_pComboSetlist, setlists);
	enable(YargTheme::SETLIST, !setlists.empty());
	updateYears();
}

void YargCareerNewWidget::updateYears()
{
	const int first = _pComboFirst->currentData().toInt();
	const int last = _pComboLast->currentData().toInt();
	const int count = (last-first)/YargTheme::DECADE+1;
	if (first>last || count>YargCareer::MAX_TIERS)
	{
		_pLabelYears->setText(first>last ? tr("The last years must be after the first ones.") : tr("%1 tiers at most").arg(int(YargCareer::MAX_TIERS)));
		return;
	}
	QStringList counts;
	for (int decade=first; decade<=last; decade+=YargTheme::DECADE)
	{
		int songCount = 0;
		for (auto it=_years.lower_bound(decade); it!=_years.end() && it->first<decade+YargTheme::DECADE; ++it) {songCount += it->second;}
		counts << QString::number(songCount);
	}
	_pLabelYears->setText(count==1 ? tr("1 tier: %1 possible songs").arg(counts[0]) : tr("%1 tiers: %2 and %3 possible songs").arg(count).arg(counts.mid(0, count-1).join(", "), counts.last()));
}

YargTheme YargCareerNewWidget::getTheme() const
{
	YargTheme theme;
	theme.kind = _pKinds->checkedId();
	theme.firstYear = _pComboFirst->currentData().toInt();
	theme.lastYear = _pComboLast->currentData().toInt();
	const QComboBox* pCombo = theme.kind==YargTheme::STYLE ? _pComboStyle : theme.kind==YargTheme::ARTIST ? _pComboArtist : theme.kind==YargTheme::SETLIST ? _pComboSetlist : nullptr;
	theme.value = pCombo ? pCombo->currentData().toString() : QString();
	return theme;
}
