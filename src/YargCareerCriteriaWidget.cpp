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

#include "YargCareerCriteriaWidget.h"

#include "GroupFrame.h"
#include "Icons.h"
#include "SongCards.h"
#include "SongInfo.h"
#include "SongTags.h"
#include "Songs.h"
#include "WrapLayout.h"
#include "YargCareerParts.h"
#include "YargCareers.h"

#include <QtCore/QDate>
#include <QtCore/QEvent>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>

#include <algorithm>

using namespace YargCareerParts;

namespace
{
	const int MIN_TEMPO = 60;
	const int MAX_TEMPO = 220;
	const int MAX_LENGTH = 12;	// In minutes
	const int MIN_YEAR = 1950;
	const int MAX_RESULTS = 4;

	/// What is between two limits, 0 for no limit
	QString getLimitsText(int min, int max, const QString& all, const QString& unit)
	{
		const QString text = min>0 && max>0 ? YargCareerCriteriaWidget::tr("%1 to %2").arg(min).arg(max) : min>0 ? YargCareerCriteriaWidget::tr("from %1").arg(min) : max>0 ? YargCareerCriteriaWidget::tr("up to %1").arg(max) : QString();
		return text.isEmpty() ? all : unit.isEmpty() ? text : text+" "+unit;
	}

	void clear(QLayout* pLayout)
	{
		while (QLayoutItem* pItem = pLayout->takeAt(0))
		{
			if (pItem->widget())
			{
				pItem->widget()->hide();
				pItem->widget()->deleteLater(); // It can be the one which was clicked
			}
			delete pItem;
		}
	}
}

YargCareerCriteriaWidget::YargCareerCriteriaWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_bForMe(false),
	_neededCount(0),
	_bUpdating(false)
{
	setObjectName("careerCriteria");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pLayoutTitle = new QHBoxLayout();
	GroupFrame::add(pLayout, "frameCriteriaTitle")->addLayout(pLayoutTitle);
	_pLabelTitle = ElidedLabel::createTitle("labelCriteriaTitle", this);
	pLayoutTitle->addWidget(_pLabelTitle, 1);

	QScrollArea* pScroll = new QScrollArea(this);
	pScroll->setFrameShape(QFrame::NoFrame);
	pScroll->setWidgetResizable(true);
	QWidget* pContent = new QWidget(pScroll);
	QVBoxLayout* pLayoutContent = new QVBoxLayout(pContent);
	pLayoutContent->setContentsMargins(0, 0, 0, 0);
	GroupFrame::add(pLayoutContent, "frameCriteriaTechniques")->addWidget(createTechniques(pContent));
	QHBoxLayout* pLayoutBottom = new QHBoxLayout();
	pLayoutContent->addLayout(pLayoutBottom);
	for (bool bSongs : {true, false})
	{
		QWidget* pColumn = new QWidget(pContent);
		QVBoxLayout* pLayoutColumn = new QVBoxLayout(pColumn);
		pLayoutColumn->setContentsMargins(0, 0, 0, 0);
		QVBoxLayout* pFrame = GroupFrame::add(pLayoutColumn, bSongs ? "frameCriteriaSongs" : "frameCriteriaWishes", bSongs ? tr("Songs") : tr("What I like, and what I do not want"), 1);
		pFrame->addWidget(bSongs ? createSongs(pColumn) : createWishes(pColumn));
		pFrame->addStretch(1);
		pLayoutBottom->addWidget(pColumn, 1);
	}
	pLayoutContent->addStretch(1);
	pScroll->setWidget(pContent);
	pLayout->addWidget(pScroll, 1);

	QHBoxLayout* pLayoutEnd = new QHBoxLayout();
	GroupFrame::add(pLayout, "frameCriteriaCount")->addLayout(pLayoutEnd);
	_pLabelCount = new QLabel(this);
	_pLabelCount->setObjectName("labelCriteriaCount");
	_pLabelCount->setTextFormat(Qt::RichText);
	pLayoutEnd->addWidget(_pLabelCount);
	_pCounts = new CountsView(this);
	_pCounts->setObjectName("criteriaCounts");
	pLayoutEnd->addSpacing(16);
	pLayoutEnd->addWidget(_pCounts);
	pLayoutEnd->addStretch(1);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), this);
	pButtonCancel->setObjectName("buttonCriteriaCancel");
	connect(pButtonCancel, &QPushButton::clicked, this, &YargCareerCriteriaWidget::signalCancelled);
	pLayoutEnd->addWidget(pButtonCancel);
	_pButtonChoose = new QPushButton(tr("Choose the Songs"), this);
	_pButtonChoose->setObjectName("buttonCriteriaChoose");
	_pButtonChoose->setToolTip(tr("The songs of the career are chosen again with these criteria. The ones that you have changed stay"));
	connect(_pButtonChoose, &QPushButton::clicked, this, &YargCareerCriteriaWidget::signalAccepted);
	pLayoutEnd->addWidget(_pButtonChoose);
	connect(&_pSongs->getYargCareers(), &YargCareers::signalChanged, this, [this]()
	{
		if (isVisible())
		{
			updateRefusals();
			updateCount();
		}
	});
	connect(_pSongs, &Songs::signalChanged, this, [this]()
	{
		if (isVisible()) {updateCount();}
	});
}

/// The hands on the left, the feet and the rhythm on the right, as in the list of the songs
QWidget* YargCareerCriteriaWidget::createTechniques(QWidget* pParent)
{
	QWidget* pContent = new QWidget(pParent);
	QVBoxLayout* pLayout = new QVBoxLayout(pContent);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pLayoutTitle = new QHBoxLayout();
	pLayoutTitle->addWidget(createLabel(tr("Techniques"), pContent, true));
	_pLabelWeak = createLabel(QString(), pContent, false, true);
	_pLabelWeak->setObjectName("labelWeakTechniques");
	pLayoutTitle->addWidget(_pLabelWeak, 1);
	QPushButton* pButtonWeak = new QPushButton(tr("Work on What I Miss the Most"), pContent);
	pButtonWeak->setObjectName("buttonWeakTechniques");
	pButtonWeak->setToolTip(tr("The techniques whose songs you play worse than your other songs with the same difficulty"));
	connect(pButtonWeak, &QPushButton::clicked, this, [this]()
	{
		const QList<int> techniques = _pSongs->getYargCareers().findWeakTechniques();
		for (int technique : techniques) {_criteria.techniques[size_t(technique)] = YargCareer::WORK_ON;}
		display();
		_pLabelWeak->setText(techniques.isEmpty() ? tr("No technique is clearly missed more than the other ones in your songs.") : QString());
	});
	pLayoutTitle->addWidget(pButtonWeak);
	QPushButton* pButtonClear = new QPushButton(tr("Clear"), pContent);
	pButtonClear->setObjectName("buttonClearTechniques");
	connect(pButtonClear, &QPushButton::clicked, this, [this]()
	{
		_criteria.techniques.fill(YargCareer::ANY);
		display();
	});
	pLayoutTitle->addWidget(pButtonClear);
	pLayout->addLayout(pLayoutTitle);

	QHBoxLayout* pLayoutColumns = new QHBoxLayout();
	pLayoutColumns->setSpacing(28);
	pLayout->addLayout(pLayoutColumns);
	QGridLayout* pColumns[2];
	for (QGridLayout*& rpColumn : pColumns)
	{
		rpColumn = new QGridLayout();
		rpColumn->setVerticalSpacing(3);
		rpColumn->setColumnStretch(1, 1);
		pLayoutColumns->addLayout(rpColumn, 1);
	}
	int group = -1;
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		QGridLayout* pColumn = pColumns[SongTechniques::getGroup(i)==SongTechniques::HANDS ? 0 : 1];
		if (SongTechniques::getGroup(i)!=group)
		{
			group = SongTechniques::getGroup(i);
			pColumn->addWidget(createLabel(SongTechniques::getGroupName(group), pContent, true), pColumn->rowCount(), 0, 1, -1);
		}
		const int row = pColumn->rowCount();
		QLabel* pLabel = createLabel(SongTechniques::getName(i), pContent);
		pLabel->setToolTip(SongTechniques::getToolTip(i));
		WishControl* pControl = new WishControl(pContent);
		pControl->setObjectName("wish_"+SongTechniques::getKey(i));
		pControl->onChanged = [this, i, pControl]()
		{
			_criteria.techniques[size_t(i)] = pControl->getWish();
			onChanged();
		};
		pColumn->addWidget(new SongTagIcon(i, pContent), row, 0);
		pColumn->addWidget(pLabel, row, 1);
		pColumn->addWidget(pControl, row, 2);
		_wishes.push_back(pControl);
	}
	QHBoxLayout* pLayoutWork = new QHBoxLayout();
	QLabel* pLabelWork = createLabel(tr("Songs to work on, in each tier: at least"), pContent);
	pLabelWork->setToolTip(tr("If they exist: a rare technique is not in the easy songs"));
	pLayoutWork->addWidget(pLabelWork, 1);
	_pSpinWork = new QSpinBox(pContent);
	_pSpinWork->setObjectName("spinWorkSongs");
	_pSpinWork->setRange(1, YargCareer::MAX_SONGS);
	_pSpinWork->setFocusPolicy(Qt::StrongFocus); // The mouse wheel only changes the clicked one
	_pSpinWork->installEventFilter(this);
	connect(_pSpinWork, &QSpinBox::valueChanged, this, [this](int value)
	{
		_criteria.workCount = value;
		onChanged();
	});
	pLayoutWork->addWidget(_pSpinWork);
	pColumns[1]->addLayout(pLayoutWork, pColumns[1]->rowCount(), 0, 1, -1);
	for (QGridLayout* pColumn : pColumns) {pColumn->setRowStretch(pColumn->rowCount(), 1);}
	return pContent;
}

QWidget* YargCareerCriteriaWidget::createSongs(QWidget* pParent)
{
	QWidget* pContent = new QWidget(pParent);
	QGridLayout* pLayout = new QGridLayout(pContent);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setColumnStretch(1, 1);
	const auto addRange = [&](const char* szName, const QString& name, int min, int max, int step, QLabel*& rpLabel, int& rMin, int& rMax)
	{
		const int row = pLayout->rowCount();
		RangeControl* pControl = new RangeControl(min, max, step, pContent);
		pControl->setObjectName(szName);
		pControl->setAccessibleName(name);
		pControl->onChanged = [this, pControl, &rMin, &rMax]()
		{
			rMin = pControl->getMin();
			rMax = pControl->getMax();
			onChanged();
		};
		rpLabel = createLabel(QString(), pContent);
		rpLabel->setObjectName(QString("label_")+szName);
		rpLabel->setMinimumWidth(rpLabel->fontMetrics().horizontalAdvance("1950 to 2027 bpm"));
		pLayout->addWidget(createLabel(name, pContent), row, 0);
		pLayout->addWidget(pControl, row, 1);
		pLayout->addWidget(rpLabel, row, 2);
		return pControl;
	};
	_pTempo = addRange("rangeTempo", tr("Tempo"), MIN_TEMPO, MAX_TEMPO, 5, _pLabelTempo, _criteria.minTempo, _criteria.maxTempo);
	_pLength = addRange("rangeLength", tr("Length"), 0, MAX_LENGTH, 1, _pLabelLength, _criteria.minLength, _criteria.maxLength);
	_pYears = addRange("rangeYears", tr("Years"), MIN_YEAR, QDate::currentDate().year(), 1, _pLabelYears, _criteria.minYear, _criteria.maxYear);
	int row = pLayout->rowCount();
	pLayout->addWidget(createLabel(tr("Played before"), pContent), row, 0);
	_pComboPlayed = new QComboBox(pContent);
	_pComboPlayed->setObjectName("comboPlayedBefore");
	_pComboPlayed->setFocusPolicy(Qt::StrongFocus);
	_pComboPlayed->installEventFilter(this);
	_pComboPlayed->addItem(tr("Played or not"), int(SongAnalysis::ALL));
	_pComboPlayed->addItem(tr("Only the played ones"), int(SongAnalysis::PLAYED));
	_pComboPlayed->addItem(tr("Only the other ones"), int(SongAnalysis::NOT_PLAYED));
	connect(_pComboPlayed, &QComboBox::currentIndexChanged, this, [this]()
	{
		_criteria.kind = _pComboPlayed->currentData().toInt();
		onChanged();
	});
	pLayout->addWidget(_pComboPlayed, row, 1, Qt::AlignLeft);
	const auto addCheck = [&](const char* szName, const QString& text, const QString& toolTip, bool& rValue)
	{
		QCheckBox* pCheck = new QCheckBox(text, pContent);
		pCheck->setObjectName(szName);
		pCheck->setToolTip(toolTip);
		connect(pCheck, &QCheckBox::toggled, this, [this, &rValue](bool state)
		{
			rValue = state;
			onChanged();
		});
		pLayout->addWidget(pCheck, pLayout->rowCount(), 0, 1, -1);
		return pCheck;
	};
	_pCheckTempoUp = addCheck("checkTempoUp", tr("The tempo goes up with the tiers"), tr("Slow songs first, and the fastest ones at the end. The difficulty still goes up"), _criteria.bTempoUp);
	_pCheckArtistOnce = addCheck("checkArtistOnce", tr("Each artist only once"), tr("Another song of an artist is only chosen if there is nobody else"), _criteria.bArtistOnce);
	_pCheckElite = addCheck("checkCareerElite", tr("Only songs with a track for the Elite Drums"), tr("The songs written for the drums of a real kit: open hi-hat, flams, ghost notes, two crashes"), _criteria.bElite);
	return pContent;
}

QWidget* YargCareerCriteriaWidget::createWishes(QWidget* pParent)
{
	QWidget* pContent = new QWidget(pParent);
	QVBoxLayout* pLayout = new QVBoxLayout(pContent);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(createLabel(tr("Styles"), pContent, false, true));
	_pStyles = new QWidget(pContent);
	_pStyles->setObjectName("criteriaStyles");
	(new WrapLayout(_pStyles))->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(_pStyles);
	pLayout->addSpacing(8);
	pLayout->addWidget(createLabel(tr("Never these songs and artists, in all my careers"), pContent, false, true));
	_pRefusals = new QWidget(pContent);
	_pRefusals->setObjectName("criteriaRefusals");
	(new WrapLayout(_pRefusals))->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(_pRefusals);
	_pEditSearch = new QLineEdit(pContent);
	_pEditSearch->setObjectName("editRefusalSearch");
	_pEditSearch->setPlaceholderText(tr("Add a song or an artist..."));
	_pEditSearch->setClearButtonEnabled(true);
	connect(_pEditSearch, &QLineEdit::textChanged, this, &YargCareerCriteriaWidget::updateSearch);
	pLayout->addWidget(_pEditSearch);
	_pResults = new SongCards(_pSongs, MAX_RESULTS, pContent);
	_pResults->setObjectName("refusalResults");
	_pResults->hide();
	connect(_pResults, &SongCards::signalAdd, this, [this](const QString& songId, QPushButton* pButton)
	{
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
		if (!pSong)
		{
			return;
		}
		const YargRefusal song = {songId, pSong->title, pSong->artist};
		const YargRefusal artist = {QString(), QString(), pSong->artist};
		QMenu menu;
		menu.setObjectName("menuRefusal");
		menu.addAction(tr("Never This Song"), this, [this, song]() {_pSongs->getYargCareers().addRefusal(song);});
		if (!artist.artist.isEmpty())
		{
			menu.addAction(tr("Never %1").arg(QString(artist.artist).replace('&', "&&")), this, [this, artist]() {_pSongs->getYargCareers().addRefusal(artist);});
		}
		menu.exec(pButton->mapToGlobal(QPoint(0, pButton->height())));
	});
	pLayout->addWidget(_pResults);
	return pContent;
}

bool YargCareerCriteriaWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	const QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void YargCareerCriteriaWidget::setCareer(const YargCareer& career)
{
	_criteria = career.criteria;
	_bForMe = career.bForMe;
	_neededCount = career.tierCount*career.songCount;
	_pLabelTitle->setName(tr("Criteria: %1").arg(career.name));
	_pEditSearch->clear();
	display();
	updateRefusals();
}

void YargCareerCriteriaWidget::display()
{
	_bUpdating = true;
	for (size_t i=0; i<_wishes.size(); ++i) {_wishes[i]->setWish(_criteria.techniques[i]);}
	_pSpinWork->setValue(_criteria.workCount);
	_pTempo->setRange(_criteria.minTempo, _criteria.maxTempo);
	_pLength->setRange(_criteria.minLength, _criteria.maxLength);
	_pYears->setRange(_criteria.minYear, _criteria.maxYear);
	_pComboPlayed->setCurrentIndex(std::max(0, _pComboPlayed->findData(_criteria.kind)));
	_pCheckTempoUp->setChecked(_criteria.bTempoUp);
	_pCheckArtistOnce->setChecked(_criteria.bArtistOnce);
	_pCheckElite->setChecked(_criteria.bElite);
	_bUpdating = false;
	updateStyles();
	onChanged();
}

void YargCareerCriteriaWidget::onChanged()
{
	if (!_bUpdating)
	{
		_pLabelWeak->clear();
		updateTexts();
		updateCount();
	}
}

void YargCareerCriteriaWidget::updateTexts()
{
	_pSpinWork->setEnabled(!_criteria.getTechniques(YargCareer::WORK_ON).isEmpty());
	_pLabelTempo->setText(getLimitsText(_criteria.minTempo, _criteria.maxTempo, tr("any"), tr("bpm")));
	_pLabelLength->setText(getLimitsText(_criteria.minLength, _criteria.maxLength, tr("any"), tr("min")));
	_pLabelYears->setText(getLimitsText(_criteria.minYear, _criteria.maxYear, tr("all"), QString()));
}

void YargCareerCriteriaWidget::updateStyles()
{
	clear(_pStyles->layout());
	for (QString* pOnly : {&_criteria.onlyStyle, &_criteria.onlyArtist}) // Chosen for the new career
	{
		if (!pOnly->isEmpty())
		{
			QPushButton* pButton = new QPushButton(Icons::get(Icons::REMOVE), tr("Only %1").arg(QString(*pOnly).replace('&', "&&")), _pStyles);
			pButton->setObjectName("buttonOnly");
			pButton->setToolTip(tr("Click to accept the other ones too"));
			connect(pButton, &QPushButton::clicked, this, [this, pOnly]()
			{
				pOnly->clear();
				updateStyles();
				onChanged();
			});
			_pStyles->layout()->addWidget(pButton);
		}
	}
	for (QStringList* pStyles : {&_criteria.moreStyles, &_criteria.refusedStyles})
	{
		const bool bMore = pStyles==&_criteria.moreStyles;
		for (const QString& style : *pStyles)
		{
			QPushButton* pButton = new QPushButton(Icons::get(Icons::REMOVE), (bMore ? tr("More %1") : tr("No %1")).arg(QString(style).replace('&', "&&")), _pStyles);
			pButton->setObjectName(bMore ? "buttonMoreStyle" : "buttonNoStyle");
			pButton->setToolTip(tr("Click to remove this choice"));
			connect(pButton, &QPushButton::clicked, this, [this, pStyles, style]()
			{
				pStyles->removeAll(style);
				updateStyles();
				onChanged();
			});
			_pStyles->layout()->addWidget(pButton);
		}
	}
	QPushButton* pButtonAdd = new QPushButton(Icons::get(Icons::ADD), tr("Style"), _pStyles);
	pButtonAdd->setObjectName("buttonAddStyle");
	QMenu* pMenu = new QMenu(pButtonAdd);
	pMenu->setObjectName("menuStyles");
	connect(pMenu, &QMenu::aboutToShow, this, [this, pMenu]() {fillStyleMenu(pMenu);});
	pButtonAdd->setMenu(pMenu);
	_pStyles->layout()->addWidget(pButtonAdd);
	_pStyles->updateGeometry();
}

void YargCareerCriteriaWidget::fillStyleMenu(QMenu* pMenu)
{
	pMenu->clear();
	const QStringList styles = _pSongs->getYargCareers().getStyles();
	for (QStringList* pStyles : {&_criteria.moreStyles, &_criteria.refusedStyles})
	{
		const bool bMore = pStyles==&_criteria.moreStyles;
		QStringList* pOthers = bMore ? &_criteria.refusedStyles : &_criteria.moreStyles;
		QMenu* pSubMenu = pMenu->addMenu(bMore ? tr("More songs of this style") : tr("No song of this style"));
		pSubMenu->setObjectName(bMore ? "menuMoreStyles" : "menuNoStyles");
		pSubMenu->setStyleSheet("QMenu {menu-scrollable: 1;}"); // There can be a hundred of them
		for (const QString& style : styles)
		{
			pSubMenu->addAction(QString(style).replace('&', "&&"), this, [this, pStyles, pOthers, style]()
			{
				pOthers->removeAll(style);
				pStyles->removeAll(style);
				pStyles->append(style);
				QMetaObject::invokeMethod(this, [this]() {updateStyles(); onChanged();}, Qt::QueuedConnection); // The button of this menu is replaced
			});
		}
	}
}

void YargCareerCriteriaWidget::updateRefusals()
{
	clear(_pRefusals->layout());
	for (const YargRefusal& refusal : _pSongs->getYargCareers().getRefusals())
	{
		QPushButton* pButton = new QPushButton(Icons::get(Icons::REMOVE), (refusal.songId.isEmpty() ? tr("All of %1").arg(refusal.artist) : refusal.getName()).replace('&', "&&"), _pRefusals);
		pButton->setObjectName("buttonRefusal");
		pButton->setToolTip(tr("Click to accept it again"));
		connect(pButton, &QPushButton::clicked, this, [this, refusal]() {_pSongs->getYargCareers().removeRefusal(refusal);});
		_pRefusals->layout()->addWidget(pButton);
	}
	_pRefusals->setVisible(!_pSongs->getYargCareers().getRefusals().empty());
	_pRefusals->updateGeometry();
}

void YargCareerCriteriaWidget::updateSearch()
{
	std::vector<SongCards::Card> cards;
	for (const SongAnalysis::Song& song : _pSongs->searchSongs(_pEditSearch->text())) {cards.push_back(SongCards::createCard(song));}
	_pResults->setCards(cards, tr("No song with this text."));
	_pResults->setVisible(!_pEditSearch->text().simplified().isEmpty());
}

void YargCareerCriteriaWidget::updateCount()
{
	const YargCareerChooser chooser = _pSongs->getYargCareers().createChooser(_criteria, _bForMe);
	const auto counts = chooser.getCounts();
	_pCounts->setCounts(std::vector<int>(counts.begin(), counts.end()));
	_pLabelCount->setText(QString("<b>%1</b><br>%2").arg(tr("%1 songs are possible, %2 are needed").arg(chooser.getCount()).arg(_neededCount),
		chooser.getCount()<_neededCount ? tr("Not enough: remove a criterion") : tr("From the easiest to the hardest")));
	_pButtonChoose->setEnabled(chooser.getCount()>0);
}
