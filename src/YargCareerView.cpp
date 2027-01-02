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

#include "YargCareerView.h"

#include "BorderFrame.h"
#include "GroupFrame.h"
#include "Icons.h"
#include "PatternView.h"
#include "PatternsWidget.h"
#include "SongCards.h"
#include "Songs.h"
#include "ToggleSwitch.h"
#include "WrapLayout.h"
#include "YargCareerGameWidget.h"
#include "YargCareerParts.h"
#include "YargCareers.h"

#include <QtCore/QEvent>
#include <QtCore/QTimer>
#include <QtGui/QPainter>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QSpinBox>

#include <algorithm>

using namespace YargCareerParts;

namespace
{
	const QChar STAR(0x2605);
	const int LEFT_WIDTH = 250;
	const int MAX_RESULTS = 4;

	QString getPercentText(double percent)
	{
		SongResult result;
		result.percent = percent;
		return percent<0 ? QString() : result.getPercentText();
	}

	QString getDateText(const QDateTime& date)
	{
		const QDate today = QDate::currentDate();
		return date.date()==today ? YargCareerView::tr("Today") : QLocale().toString(date.date(), date.date().year()==today.year() ? "d MMM" : "d MMM yyyy");
	}

	/// The title of a tier, which opens it or closes it
	class TierButton : public QAbstractButton
	{
	public:
		TierButton(int number, bool bLight, bool bOpen, QWidget* pParent):QAbstractButton(pParent), _number(number), _bLight(bLight), _bOpen(bOpen)
		{
			setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
			setFocusPolicy(Qt::StrongFocus);
			setCursor(Qt::PointingHandCursor);
		}

		QSize sizeHint() const override {return layout()->sizeHint();}
		QSize minimumSizeHint() const override {return layout()->minimumSize();}

		static const int NUMBER_WIDTH = 42;
		static const int ARROW_WIDTH = 24;

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			QColor color = palette().color(QPalette::WindowText);
			color.setAlphaF(underMouse() ? 0.08f : 0.03f);
			painter.setPen(hasFocus() ? palette().color(QPalette::Highlight) : Qt::transparent);
			painter.setBrush(color);
			painter.drawRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
			painter.setPen(palette().color(QPalette::WindowText));
			painter.drawText(QRect(width()-ARROW_WIDTH, 0, ARROW_WIDTH-6, height()), Qt::AlignCenter, QChar(_bOpen ? 0x25BE : 0x25B8));
			painter.setOpacity(_bLight ? 0.55 : 1);
			drawNumber(painter, QRectF(10, height()/2.-11, 22, 22), _number, font());
		}

		void enterEvent(QEnterEvent*) override {update();}
		void leaveEvent(QEvent*) override {update();}

	private:
		int		_number;
		bool	_bLight;
		bool	_bOpen;
	};

	QWidget* createSwitchedScroll(QScrollArea*& rpScroll, QWidget* pParent)
	{
		rpScroll = new QScrollArea(pParent);
		rpScroll->setFrameShape(QFrame::NoFrame);
		rpScroll->setWidgetResizable(true);
		rpScroll->viewport()->setAutoFillBackground(false); // The color of the frame
		return rpScroll;
	}

	QPushButton* createButton(const char* szName, const QString& text, QWidget* pParent, const std::function<void()>& onClicked)
	{
		QPushButton* pButton = new QPushButton(text, pParent);
		pButton->setObjectName(szName);
		// Not in the click: the button is often replaced
		QObject::connect(pButton, &QPushButton::clicked, pButton, onClicked, Qt::QueuedConnection);
		return pButton;
	}

	/// A name on the left, a value on the right
	void addLine(QGridLayout* pLayout, const QString& name, const QString& value, QWidget* pParent)
	{
		const int row = pLayout->rowCount();
		pLayout->addWidget(createLabel(name, pParent), row, 0);
		pLayout->addWidget(createLabel(value, pParent, true), row, 1, Qt::AlignRight);
	}

	QLabel* createRichLabel(const QString& text, QWidget* pParent)
	{
		QLabel* pLabel = new QLabel(text, pParent);
		pLabel->setTextFormat(Qt::RichText);
		return pLabel;
	}

	QString getStarsText(const QString& text) {return QString("<span style=\"color:%1\">%2</span> %3").arg(COLOR_STARS.name()).arg(STAR).arg(text);}
}

YargCareerView::YargCareerView(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_rCareers(pSongs->getYargCareers()),
	_bEdited(false),
	_bGame(false),
	_bUpdating(false),
	_bImpossible(false),
	_bAdding(false),
	_pSummary(nullptr)
{
	setObjectName("careerView");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pLayoutTitle = new QHBoxLayout();
	GroupFrame::add(pLayout, "frameCareerTitle")->addLayout(pLayoutTitle);
	QPushButton* pButtonBack = createButton("buttonCareerBack", tr("All the YARG Careers"), this, [this]() {emit signalClosed();});
	pButtonBack->setIcon(Icons::get(Icons::PREVIOUS));
	pLayoutTitle->addWidget(pButtonBack);
	_pLabelName = ElidedLabel::createTitle("labelCareerName", this);
	pLayoutTitle->addSpacing(8);
	pLayoutTitle->addWidget(_pLabelName);
	pLayoutTitle->addWidget(createButton("buttonCareerRename", tr("Rename..."), this, [this]()
	{
		const YargCareer* pCareer = find();
		const QString id = _id;
		bool bOk = false;
		const QString name = pCareer ? QInputDialog::getText(this, tr("Rename"), tr("Name of the career:"), QLineEdit::Normal, pCareer->name, &bOk) : QString();
		if (bOk) {_rCareers.rename(id, name);}
	}));
	pLayoutTitle->addStretch(1);
	_pLabelYarg = createLabel(QString(), this, false, true);
	pLayoutTitle->addWidget(_pLabelYarg);
	pLayoutTitle->addWidget(createLabel(tr("In YARG"), this));
	_pSwitch = new ToggleSwitch(this);
	_pSwitch->setObjectName("switchCareerInYarg");
	_pSwitch->setAccessibleName(tr("In YARG"));
	_pSwitch->setToolTip(tr("Copies this career in YARG 0.16 or later. Close YARG before, then start it again"));
	connect(_pSwitch, &QAbstractButton::clicked, this, [this](bool state)
	{
		const QString& error = _rCareers.setInYarg(_id, state);
		if (!error.isEmpty())
		{
			updateCareer();
			QMessageBox::warning(this, tr("In YARG"), error);
		}
	});
	pLayoutTitle->addWidget(_pSwitch);

	QHBoxLayout* pLayoutContent = new QHBoxLayout();
	pLayout->addLayout(pLayoutContent, 1);
	QWidget* pLeft = new QWidget(this);
	pLeft->setFixedWidth(LEFT_WIDTH);
	QVBoxLayout* pLayoutLeft = new QVBoxLayout(pLeft);
	pLayoutLeft->setContentsMargins(0, 0, 0, 0);
	QVBoxLayout* pFrameLeft = GroupFrame::add(pLayoutLeft, "frameCareerSettings", QString(), 1);
	QScrollArea* pScrollSettings = nullptr;
	_pSettings = createSwitchedScroll(pScrollSettings, this); // In a small window
	QWidget* pSettings = createSettings();
	pScrollSettings->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	pScrollSettings->setWidget(pSettings);
	pSettings->setAutoFillBackground(false); // Set by the area
	pFrameLeft->addWidget(_pSettings);
	pFrameLeft->addWidget(createSwitchedScroll(_pScrollLeft, this));
	pLayoutContent->addWidget(pLeft);
	QWidget* pRight = new QWidget(this);
	QVBoxLayout* pLayoutRight = new QVBoxLayout(pRight);
	pLayoutRight->setContentsMargins(0, 0, 0, 0);
	QVBoxLayout* pFrameRight = GroupFrame::add(pLayoutRight, "frameCareerTiers", QString(), 1);
	pFrameRight->addWidget(createSwitchedScroll(_pScroll, this));
	pFrameRight->addWidget(createSwitchedScroll(_pScrollGame, this));
	_pGame = new YargCareerGameWidget(_pSongs, this);
	_pScrollGame->setWidget(_pGame);
	_pGame->setAutoFillBackground(false); // Set by the area
	_pScrollGame->hide();
	pLayoutContent->addWidget(pRight, 1);
}

QWidget* YargCareerView::createSettings()
{
	QWidget* pContent = new QWidget(this);
	QVBoxLayout* pLayout = new QVBoxLayout(pContent);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QGridLayout* pGrid = new QGridLayout();
	pGrid->setColumnStretch(0, 1);
	pLayout->addWidget(createLabel(tr("The career"), pContent, true));
	pLayout->addLayout(pGrid);
	const auto addSpin = [&](QGridLayout* pGridSpin, const char* szName, const QString& text, int max, const std::function<void(int)>& onChanged, QLabel** ppLabel=nullptr)
	{
		QLabel* pLabel = createLabel(text, pContent);
		QSpinBox* pSpin = new QSpinBox(pContent);
		pSpin->setObjectName(szName);
		pSpin->setAccessibleName(text);
		pSpin->setRange(1, max);
		pSpin->setKeyboardTracking(false);
		pSpin->setFocusPolicy(Qt::StrongFocus); // The mouse wheel only changes the clicked one
		pSpin->installEventFilter(this);
		connect(pSpin, &QSpinBox::valueChanged, this, [this, onChanged](int value)
		{
			if (!_bUpdating) {onChanged(value);}
		});
		const int row = pGridSpin->rowCount();
		pGridSpin->addWidget(pLabel, row, 0);
		pGridSpin->addWidget(pSpin, row, 1);
		if (ppLabel) {*ppLabel = pLabel;}
		return pSpin;
	};
	_pSpinTiers = addSpin(pGrid, "spinCareerTiers", tr("Tiers"), YargCareer::MAX_TIERS, [this](int value) {change([value](YargCareer& rCareer) {rCareer.tierCount = value;}, true);});
	_pSpinSongs = addSpin(pGrid, "spinCareerSongs", tr("Songs in each tier"), YargCareer::MAX_SONGS, [this](int value) {change([value](YargCareer& rCareer) {rCareer.songCount = value;}, true);});
	pLayout->addSpacing(6);
	pLayout->addWidget(createLabel(tr("Difficulty"), pContent, true));
	_pChoiceDifficulty = new ChoiceControl({tr("For me"), tr("Written")}, {palette().color(QPalette::Highlight), palette().color(QPalette::Highlight)}, pContent);
	_pChoiceDifficulty->setObjectName("choiceCareerDifficulty");
	_pChoiceDifficulty->onChanged = [this]()
	{
		const bool bForMe = _pChoiceDifficulty->getChoice()==0;
		change([bForMe](YargCareer& rCareer) {rCareer.bForMe = bForMe;}, true);
	};
	pLayout->addWidget(_pChoiceDifficulty);
	QGridLayout* pGridDots = new QGridLayout();
	pGridDots->setColumnStretch(0, 1);
	pLayout->addLayout(pGridDots);
	for (bool bFirst : {true, false})
	{
		Dots* pDots = new Dots(pContent);
		pDots->setObjectName(bFirst ? "dotsFirstTier" : "dotsLastTier");
		pDots->setEditable([this, bFirst](int drums)
		{
			change([bFirst, drums](YargCareer& rCareer)
			{
				(bFirst ? rCareer.firstDrums : rCareer.lastDrums) = drums;
				for (YargCareer::Tier& rTier : rCareer.tiers) {rTier.shift = 0;} // The user decides
			}, true);
		});
		const int row = pGridDots->rowCount();
		QLabel* pLabel = createLabel(QString(), pContent);
		pGridDots->addWidget(pLabel, row, 0);
		pGridDots->addWidget(pDots, row, 1, Qt::AlignRight);
		(bFirst ? _pDotsFirst : _pDotsLast) = pDots;
		(bFirst ? _pLabelFirst : _pLabelLast) = pLabel;
	}
	_pLabelDifficulty = createLabel(QString(), pContent, false, true);
	_pLabelDifficulty->setWordWrap(true);
	pLayout->addWidget(_pLabelDifficulty);
	pLayout->addSpacing(6);
	pLayout->addWidget(createLabel(tr("Criteria"), pContent, true));
	_pLabelCriteria = createRichLabel(QString(), pContent);
	_pLabelCriteria->setObjectName("labelCareerCriteria");
	_pLabelCriteria->setWordWrap(true);
	pLayout->addWidget(_pLabelCriteria);
	_pButtonCriteria = createButton("buttonCareerCriteria", tr("Change the Criteria..."), pContent, [this]() {emit signalCriteria();});
	pLayout->addWidget(_pButtonCriteria);
	pLayout->addSpacing(6);
	pLayout->addWidget(createLabel(tr("The next tier opens with"), pContent, true));
	for (bool bStars : {true, false})
	{
		QRadioButton* pRadio = new QRadioButton(bStars ? tr("Stars") : tr("Finished songs"), pContent);
		pRadio->setObjectName(bStars ? "radioCareerStars" : "radioCareerSongs");
		connect(pRadio, &QRadioButton::toggled, this, [this, bStars](bool state)
		{
			if (state && !_bUpdating) {change([bStars](YargCareer& rCareer) {rCareer.unlock = bStars ? YargCareer::STARS : YargCareer::FINISHED_SONGS;}, false);}
		});
		pLayout->addWidget(pRadio);
		(bStars ? _pRadioStars : _pRadioSongs) = pRadio;
	}
	QGridLayout* pGridUnlock = new QGridLayout();
	pGridUnlock->setColumnStretch(0, 1);
	pLayout->addLayout(pGridUnlock);
	_pSpinUnlock = addSpin(pGridUnlock, "spinCareerUnlock", QString(), YargCareer::MAX_STARS, [this](int value)
	{
		change([value](YargCareer& rCareer) {(rCareer.unlock==YargCareer::STARS ? rCareer.stars : rCareer.finishedSongs) = value;}, false);
	}, &_pLabelUnlock);
	pLayout->addSpacing(6);
	pLayout->addWidget(createLabel(tr("Bonus tier"), pContent, true));
	_pComboBonus = new QComboBox(pContent);
	_pComboBonus->setObjectName("comboCareerBonus");
	_pComboBonus->setAccessibleName(tr("Bonus tier"));
	_pComboBonus->setToolTip(tr("%1 more songs after the last tier. YARG does not count their stars for the other tiers").arg(int(YargCareer::BONUS_SONGS)));
	_pComboBonus->addItems({tr("None"), tr("Challenge: your hardest songs"), tr("For fun: your favorite songs")}); // In the order of YargCareer::Bonus
	_pComboBonus->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	_pComboBonus->setFocusPolicy(Qt::StrongFocus);
	_pComboBonus->installEventFilter(this);
	connect(_pComboBonus, &QComboBox::activated, this, [this](int bonus)
	{
		_bImpossible = !_rCareers.setBonus(_id, bonus);
		if (_bImpossible) {updateCareer();}
	}, Qt::QueuedConnection);
	pLayout->addWidget(_pComboBonus);
	pLayout->addSpacing(6);
	_pButtonChoose = createButton("buttonCareerChoose", QString(), pContent, [this]() {change([](YargCareer&) {}, true);});
	pLayout->addWidget(_pButtonChoose);
	QLabel* pLabelStay = createLabel(tr("The songs that you have changed stay, as the ones already finished in this career."), pContent, false, true);
	pLabelStay->setWordWrap(true);
	pLayout->addWidget(pLabelStay);
	QPushButton* pButtonGame = createButton("buttonCareerGame", tr("In the Game..."), pContent, [this]() {showGame(true);});
	pButtonGame->setToolTip(tr("The pictures, the messages and the places that YARG shows during this career"));
	pLayout->addWidget(pButtonGame);
	_pButtonProgress = createButton("buttonCareerProgress", tr("See the Progress"), pContent, [this]()
	{
		_bEdited = false;
		updateCareer();
	});
	pLayout->addWidget(_pButtonProgress);
	pLayout->addStretch(1);
	return pContent;
}

bool YargCareerView::eventFilter(QObject* pObject, QEvent* pEvent)
{
	const QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void YargCareerView::changeEvent(QEvent* pEvent)
{
	QWidget::changeEvent(pEvent);
	if (pEvent->type()==QEvent::PaletteChange && isVisible())
	{
		QTimer::singleShot(0, this, &YargCareerView::updateCareer); // The colored texts
	}
}

const YargCareer* YargCareerView::find() const {return _rCareers.find(_id);}

void YargCareerView::setCareer(const QString& id)
{
	if (id!=_id) {_kept.clear();}
	_id = id;
	_bEdited = false;
	_bGame = false;
	_bImpossible = false;
	_bAdding = false;
	_search.clear();
	_openTier.clear();
	const YargCareer* pCareer = find();
	if (pCareer && !pCareer->tiers.empty())
	{
		// Where the user is
		const YargCareerProgress& progress = _rCareers.getProgress(*pCareer);
		size_t tier = 0;
		for (size_t i=0; i<progress.tiers.size() && progress.isStarted(); ++i)
		{
			if (progress.tiers[i].bOpen)
			{
				tier = i;
				if (progress.tiers[i].finishedCount<int(progress.tiers[i].songs.size()))
				{
					break;
				}
			}
		}
		_openTier = pCareer->tiers[tier].id;
	}
	_pScroll->verticalScrollBar()->setValue(0);
	updateCareer();
}

void YargCareerView::change(const std::function<void(YargCareer&)>& edit, bool bChoose)
{
	const YargCareer* pCareer = find();
	if (pCareer)
	{
		YargCareer career = *pCareer;
		edit(career);
		_bImpossible = false;
		if (!bChoose)
		{
			_rCareers.set(career);
		}
		else if (!_rCareers.choose(career))
		{
			_bImpossible = true;
			QTimer::singleShot(0, this, &YargCareerView::updateCareer); // The previous settings, after the signal of the control
		}
	}
}

void YargCareerView::practice(const QString& songId)
{
	_pSongs->setSelection(QStringList(songId));
	for (QWidget* pParent = _pSongs->getTab(); pParent; pParent = pParent->parentWidget())
	{
		if (QDockWidget* pDock = qobject_cast<QDockWidget*>(pParent))
		{
			pDock->show();
			pDock->raise();
			break;
		}
	}
}

void YargCareerView::updateCareer()
{
	const YargCareer* pCareer = find();
	if (!pCareer)
	{
		return;
	}
	const YargCareer career = *pCareer;
	const YargCareerProgress progress = _rCareers.getProgress(career);
	const bool bEdited = isEdited(progress);
	_pLabelName->setName(career.name);
	_pLabelYarg->setText(progress.isStarted() ? tr("The progress is read in YARG.") : QString());
	_pSwitch->setChecked(!career.edition.isEmpty());
	_pSettings->setVisible(bEdited && !_bGame);
	_pScrollLeft->setVisible(!bEdited || _bGame);
	_pScroll->setVisible(!_bGame);
	_pScrollGame->setVisible(_bGame);
	updateSettings(career);
	_pButtonProgress->setVisible(progress.isStarted());
	if (!bEdited || _bGame)
	{
		updateSummary(career, progress);
	}
	if (_bGame)
	{
		_pGame->setCareer(career);
		return;
	}

	// The buttons are replaced: the same one keeps the focus, and nothing scrolls
	QWidget* pOld = _pScroll->widget();
	const int position = _pScroll->verticalScrollBar()->value();
	QWidget* pFocus = pOld ? pOld->focusWidget() : nullptr;
	const QString focusName = pFocus && pFocus->hasFocus() ? pFocus->objectName() : QString();
	const qsizetype focusIndex = focusName.isEmpty() ? -1 : pOld->findChildren<QWidget*>(focusName).indexOf(pFocus);

	QWidget* pContent = new QWidget();
	QVBoxLayout* pLayout = new QVBoxLayout(pContent);
	pLayout->setContentsMargins(0, 0, 4, 0);
	addTiles(pLayout, career, progress);
	addNotice(pLayout, career, progress);
	if (!bEdited)
	{
		_rCareers.getAdaptation(career).direction!=0 ? addAdaptation(pLayout, career, progress) : addTraining(pLayout, career, progress);
	}
	for (size_t i=0; i<career.tiers.size(); ++i) {addTier(pLayout, career, progress, i);}
	pLayout->addStretch(1);
	if (pOld)
	{
		_pScroll->takeWidget();
		pOld->hide();
		pOld->deleteLater();
	}
	_pScroll->setWidget(pContent);
	pContent->setAutoFillBackground(false); // Set by the area
	if (isVisible())
	{
		pContent->show();
		layout()->activate();
		pLayout->activate();
	}
	_pScroll->verticalScrollBar()->setValue(position);
	const QList<QWidget*> widgets = focusIndex<0 ? QList<QWidget*>() : pContent->findChildren<QWidget*>(focusName);
	if (!widgets.isEmpty())
	{
		widgets[std::min(focusIndex, widgets.size()-1)]->setFocus();
	}
}

void YargCareerView::showGame(bool state)
{
	_bGame = state;
	updateCareer();
}

QString YargCareerView::getMissedText(const QString& songId) const
{
	const YargCareerLevels::Level* pLevel = _rCareers.getLevels().find(songId);
	return !pLevel || pLevel->missed<0 ? QString() : (pLevel->bPlayed ? tr("%1 missed") : tr("about %1 missed")).arg(pLevel->missed);
}

void YargCareerView::updateSettings(const YargCareer& career)
{
	_bUpdating = true;
	const bool bKnown = _rCareers.getLevels().isValid();
	const bool bShared = career.order==YargCareer::MY_SONGS;
	const bool bYears = career.order==YargCareer::YEARS;
	_pSpinSongs->setEnabled(!bShared);
	_pChoiceDifficulty->setChoice(career.bForMe ? 0 : 1);
	_pChoiceDifficulty->setEnabled(bKnown || career.bForMe);
	_pLabelDifficulty->setText(!bKnown ? tr("For me: play %1 songs in YARG before.").arg(int(SongAnalysis::Profile::MIN_SONGS)) : career.bForMe ? tr("For me: what you miss in your songs, and the patterns of each song.") : tr("Written: the difficulty given by the authors of the songs."));
	_pLabelFirst->setText(bYears ? tr("First song of a tier") : tr("First tier"));
	_pLabelLast->setText(bYears ? tr("Last song of a tier") : tr("Last tier"));
	for (bool bFirst : {true, false})
	{
		Dots* pDots = bFirst ? _pDotsFirst : _pDotsLast;
		pDots->setVisible(!bShared);
		(bFirst ? _pLabelFirst : _pLabelLast)->setVisible(!bShared);
		pDots->setAccessibleName(tr("Difficulty, %1").arg((bFirst ? _pLabelFirst : _pLabelLast)->text().toLower()));
	}
	_pComboBonus->setCurrentIndex(career.bonus);
	_pButtonCriteria->setEnabled(!bShared);
	_pButtonCriteria->setToolTip(bShared ? tr("These songs are the ones of your setlist. You can replace, add or remove them one by one") : tr("The techniques to work on or to avoid, the tempo, the styles, and the songs that you do not want"));
	_pButtonChoose->setText(bShared ? tr("Share the Songs Again") : tr("Choose the Songs Again"));
	_pSpinTiers->setValue(career.tierCount);
	_pSpinSongs->setValue(career.songCount);
	_pDotsFirst->setDrums(career.firstDrums);
	_pDotsLast->setDrums(career.lastDrums);
	const bool bStars = career.unlock==YargCareer::STARS;
	(bStars ? _pRadioStars : _pRadioSongs)->setChecked(true);
	_pLabelUnlock->setText(bStars ? tr("Stars for each song") : tr("Songs of each tier"));
	_pSpinUnlock->setAccessibleName(_pLabelUnlock->text());
	_pSpinUnlock->setMaximum(bStars ? YargCareer::MAX_STARS : career.songCount);
	_pSpinUnlock->setValue(bStars ? career.stars : std::min(career.finishedSongs, career.songCount));
	_bUpdating = false;

	const bool bDark = palette().color(QPalette::Base).lightness()<128;
	QStringList lines = career.criteria.getTexts();
	int line = 0;
	for (int wish : {YargCareer::WORK_ON, YargCareer::AVOID}) // They are the first ones
	{
		if (!career.criteria.getTechniques(wish).isEmpty())
		{
			const char* const szColor = wish==YargCareer::WORK_ON ? (bDark ? "#6fd08c" : "#166b34") : (bDark ? "#f09a8c" : "#a5281b");
			lines[line] = QString("<span style=\"color:%1\">%2</span>").arg(szColor, lines[line].toHtmlEscaped());
			++line;
		}
	}
	for (; line<lines.size(); ++line) {lines[line] = lines[line].toHtmlEscaped();}
	_pLabelCriteria->setText(bShared ? tr("The songs of a setlist") : lines.isEmpty() ? tr("All your songs, each artist only once") : lines.join("<br>"));
}

void YargCareerView::updateSummary(const YargCareer& career, const YargCareerProgress& progress)
{
	const YargCareer::Numbers numbers = _rCareers.getNumbers(career);
	QWidget* pContent = new QWidget();
	QVBoxLayout* pLayout = new QVBoxLayout(pContent);
	pLayout->setContentsMargins(0, 0, 4, 0);
	pLayout->addWidget(createLabel(tr("The whole career"), pContent, true));
	QGridLayout* pGrid = new QGridLayout();
	pGrid->setColumnStretch(0, 1);
	pLayout->addLayout(pGrid);
	addLine(pGrid, tr("Songs"), QString::number(numbers.songCount), pContent);
	addLine(pGrid, tr("Playing time"), getTimeText(numbers.length), pContent);
	addLine(pGrid, tr("Artists"), QString::number(numbers.artistCount), pContent);
	addLine(pGrid, tr("Styles"), QString::number(numbers.styles.size()), pContent);
	addLine(pGrid, tr("Tempo"), getRangeText(numbers.minTempo, numbers.maxTempo, [](double value) {return QString::number(qRound(value));}), pContent);
	if (progress.isStarted())
	{
		addLine(pGrid, tr("Started"), getDateText(progress.started), pContent);
		addLine(pGrid, tr("Last played"), getDateText(progress.last), pContent);
	}

	std::vector<std::pair<double, const YargCareer::Song*>> results;
	for (size_t i=0; i<career.tiers.size(); ++i)
	{
		for (size_t j=0; j<career.tiers[i].songs.size(); ++j)
		{
			if (progress.tiers[i].songs[j].percent>=0) {results.push_back({progress.tiers[i].songs[j].percent, &career.tiers[i].songs[j]});}
		}
	}
	std::stable_sort(results.begin(), results.end(), [](const auto& a, const auto& b) {return a.first>b.first;});
	const size_t COUNT = 2;
	const auto addResults = [&](const QString& title, size_t first, size_t last, bool bReverse)
	{
		if (first>=last)
		{
			return;
		}
		pLayout->addSpacing(8);
		pLayout->addWidget(createLabel(title, pContent, true));
		QGridLayout* pGridResults = new QGridLayout();
		pGridResults->setColumnStretch(0, 1);
		pLayout->addLayout(pGridResults);
		for (size_t i=first; i<last; ++i)
		{
			const auto& result = results[bReverse ? last-1-(i-first) : i];
			pGridResults->addWidget(new SongLink(_pSongs, *result.second, false, pContent), int(i), 0);
			pGridResults->addWidget(createLabel(getPercentText(result.first), pContent), int(i), 1);
		}
	};
	if (!_bGame)
	{
		const size_t best = std::min(COUNT, results.size());
		addResults(tr("Best results"), 0, best, false);
		addResults(tr("To work on"), std::max(best, results.size()-std::min(COUNT, results.size())), results.size(), true);
	}
	pLayout->addSpacing(8);
	pLayout->addWidget(createButton("buttonCareerChange", _bGame ? tr("Songs and Criteria...") : tr("Change the Career..."), pContent, [this]()
	{
		_bEdited = true;
		showGame(false);
	}));
	if (!_bGame)
	{
		pLayout->addWidget(createButton("buttonCareerGame", tr("In the Game..."), pContent, [this]() {showGame(true);}));
	}
	else
	{
		if (progress.isStarted())
		{
			pLayout->addWidget(createButton("buttonCareerProgress", tr("See the Progress"), pContent, [this]()
			{
				_bEdited = false;
				showGame(false);
			}));
		}
		QLabel* pLabelGame = createLabel(tr("Everything is filled by eProDrums. You can write your own messages and choose your pictures.")+(career.edition.isEmpty() ? QString() : " "+tr("Close YARG before you change something.")), pContent, false, true);
		pLabelGame->setWordWrap(true);
		pLayout->addWidget(pLabelGame);
	}
	pLayout->addStretch(1);
	if (_pSummary)
	{
		_pScrollLeft->takeWidget();
		_pSummary->hide();
		_pSummary->deleteLater();
	}
	_pSummary = pContent;
	_pScrollLeft->setWidget(pContent);
	pContent->setAutoFillBackground(false);
}

void YargCareerView::addTiles(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress)
{
	QWidget* pTiles = new QWidget(pLayout->parentWidget());
	WrapLayout* pWrap = new WrapLayout(pTiles);
	pWrap->setContentsMargins(0, 0, 0, 0);
	const auto add = [&](const QString& title, const QString& value) {pWrap->addWidget(new Tile(title, value, pTiles));};
	const YargCareer::Numbers numbers = _rCareers.getNumbers(career);
	if (isEdited(progress))
	{
		const int bonusCount = career.getTierCount()<career.tiers.size() ? int(career.tiers.back().songs.size()) : 0;
		add(tr("Songs"), bonusCount>0 ? tr("%1 + %2 bonus").arg(numbers.songCount-bonusCount).arg(bonusCount) : QString::number(numbers.songCount));
		add(tr("Playing time"), getTimeText(numbers.length));
		add(tr("Not played yet"), QString::number(numbers.notPlayedCount));
		add(tr("Artists"), QString::number(numbers.artistCount));
		add(tr("Styles"), QString::number(numbers.styles.size()));
		add(tr("Tempo"), getRangeText(numbers.minTempo, numbers.maxTempo, [](double value) {return QString::number(qRound(value));}));
	}
	else
	{
		add(tr("Songs finished"), QString("%1 / %2").arg(progress.finishedCount).arg(numbers.songCount));
		add(tr("Stars"), QString("%1 / %2").arg(progress.stars).arg(numbers.songCount*YargCareer::MAX_STARS));
		add(tr("Tiers open"), QString("%1 / %2").arg(progress.openCount).arg(career.tiers.size()));
		add(tr("Average result"), progress.percent<0 ? QString("-") : getPercentText(progress.percent));
		add(tr("Time played"), getTimeText(progress.playedTime));
		add(tr("Time left"), getTimeText(progress.remainingTime));
	}
	pLayout->addWidget(pTiles);
}

void YargCareerView::addNotice(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress)
{
	QWidget* pParent = pLayout->parentWidget();
	QLabel* pLabel = createNotice("labelCareerNotice", pParent);
	pLabel->setTextFormat(Qt::RichText);
	if (!_rCareers.isUpToDate(career))
	{
		QHBoxLayout* pLayoutNotice = new QHBoxLayout();
		pLabel->setText(tr("YARG does not have the last changes of this career. Close YARG, then send the career again."));
		pLabel->show();
		pLayoutNotice->addWidget(pLabel, 1);
		pLayoutNotice->addWidget(createButton("buttonCareerSend", tr("Send Again"), pParent, [this]()
		{
			const QString& error = _rCareers.setInYarg(_id, true);
			if (!error.isEmpty())
			{
				QMessageBox::warning(this, tr("In YARG"), error);
			}
		}));
		pLayout->addLayout(pLayoutNotice);
		return;
	}
	QString text;
	_bImpossible = _bImpossible && _rCareers.createChooser(career.criteria, career.bForMe).getCount()==0;
	if (_bImpossible)
	{
		text = tr("Nothing has changed: no song is possible now. Wait until eProDrums has read your songs, or change the criteria.");
	}
	else if (isEdited(progress) && std::any_of(career.tiers.begin(), career.tiers.end(), [](const YargCareer::Tier& tier) {return tier.songs.empty();}))
	{
		text = tr("There are not enough songs for all the tiers: change the criteria, or ask for fewer tiers. YARG does not have the empty ones.");
	}
	else if (!isEdited(progress))
	{
		const int next = YargCareers::findNextTier(career, progress);
		const auto it = progress.tiers.begin()+std::max(0, next);
		if (next>=0 && !it->bOpen)
		{
			const QString name = "<b>"+career.getTierName(size_t(it-progress.tiers.begin())).toHtmlEscaped()+"</b>";
			text = career.unlock==YargCareer::STARS ? (it->missing==1 ? tr("One more star opens %1") : tr("%2 more stars open %1").arg(QString("%1"), QString::number(it->missing)))
				: it->missing==1 ? tr("One more finished song opens %1") : tr("%2 more finished songs open %1").arg(QString("%1"), QString::number(it->missing));
			text = text.arg(name);
		}
		else
		{
			text = progress.finishedCount>=career.getSongCount() ? tr("All the songs of this career are finished.") : tr("All the tiers are open.");
		}
	}
	pLabel->setText(text);
	pLabel->setVisible(!text.isEmpty());
	pLayout->addWidget(pLabel);
}

void YargCareerView::addAdaptation(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress)
{
	const YargCareers::Adaptation adaptation = _rCareers.getAdaptation(career);
	const bool bHarder = adaptation.direction>0;
	const YargCareerProgress::Tier& state = progress.tiers[adaptation.finishedTier];
	BorderFrame* pFrame = new BorderFrame(pLayout->parentWidget(), bHarder ? QColor(26, 138, 58) : COLOR_DRUMS);
	pFrame->setObjectName("frameAdaptation");
	QVBoxLayout* pLayoutFrame = new QVBoxLayout(pFrame);
	pLayoutFrame->setContentsMargins(BorderFrame::EDGE_WIDTH+10, 9, 10, 9);
	pLayout->addWidget(pFrame);
	pLayoutFrame->addWidget(createLabel((adaptation.bFiveStars ? tr("%1 is finished: %2 on average, five stars everywhere") : tr("%1 is finished: %2 on average")).arg(career.getTierName(adaptation.finishedTier), getPercentText(state.percent)), pFrame, true));
	const int count = int(std::count_if(adaptation.changes.begin(), adaptation.changes.end(), [&](const YargCareers::Adaptation::Change& change) {return !_kept.contains(career.tiers[change.tier].songs[change.song].songId);}));
	const int others = adaptation.otherCount+int(adaptation.changes.size())-count;
	QLabel* pLabelText = createLabel((bHarder ? tr("It was easy for you. The next tiers can be a little harder: ") : tr("It was hard for you. The next tiers can be a little easier: "))
		+(count==1 ? tr("1 song changes, and the others stay (%1).").arg(others) : tr("%1 songs change, and the others stay (%2).").arg(count).arg(others)), pFrame);
	pLabelText->setObjectName("labelAdaptation");
	pLabelText->setWordWrap(true);
	pLayoutFrame->addWidget(pLabelText);
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	QPushButton* pButtonAdapt = createButton("buttonCareerAdapt", bHarder ? tr("Make Them Harder") : tr("Make Them Easier"), pFrame, [this]()
	{
		const QSet<QString> kept = _kept;
		_kept.clear();
		_rCareers.adapt(_id, &kept);
	});
	pButtonAdapt->setEnabled(count>0);
	pLayoutButtons->addWidget(pButtonAdapt);
	pLayoutButtons->addWidget(createButton("buttonCareerKeep", tr("Keep the Career as It Is"), pFrame, [this]()
	{
		_kept.clear();
		_rCareers.adapt(_id, nullptr);
	}));
	pLayoutButtons->addStretch(1);
	if (!career.edition.isEmpty()) {pLayoutButtons->addWidget(createLabel(tr("YARG must be closed"), pFrame, false, true));}
	pLayoutFrame->addLayout(pLayoutButtons);

	QGridLayout* pGrid = new QGridLayout();
	pGrid->setHorizontalSpacing(12);
	pGrid->setVerticalSpacing(3);
	pGrid->setColumnStretch(0, 1);
	pGrid->setColumnStretch(4, 1);
	pLayoutFrame->addLayout(pGrid);
	size_t tier = adaptation.finishedTier;
	for (const YargCareers::Adaptation::Change& change : adaptation.changes)
	{
		if (change.tier!=tier)
		{
			tier = change.tier;
			pGrid->addWidget(createLabel(career.getTierName(tier), pFrame, true), pGrid->rowCount(), 0, 1, -1);
		}
		pGrid->addWidget(new GroupLine(pFrame), pGrid->rowCount(), 0, 1, -1);
		const int row = pGrid->rowCount();
		const YargCareer::Song& old = career.tiers[tier].songs[change.song];
		const QString oldId = old.songId;
		const bool bKept = _kept.contains(oldId);
		const auto addDifficulty = [&](const QString& songId, int column)
		{
			const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
			if (career.bForMe || !pSong)
			{
				pGrid->addWidget(createLabel(getMissedText(songId), pFrame, false, column==1 && !bKept), row, column);
				return;
			}
			Dots* pDots = new Dots(pFrame);
			pDots->setDrums(pSong->drums);
			pGrid->addWidget(pDots, row, column);
		};
		pGrid->addWidget(new SongLink(_pSongs, old, true, pFrame), row, 0);
		addDifficulty(oldId, 1);
		pGrid->addWidget(createLabel(bKept ? QString() : QString(QChar(0x2192)), pFrame), row, 2);
		if (!bKept)
		{
			pGrid->addWidget(new Cover(_pSongs, change.newSong.songId, pFrame), row, 3);
			pGrid->addWidget(new SongLink(_pSongs, change.newSong, true, pFrame), row, 4);
			addDifficulty(change.newSong.songId, 5);
		}
		QPushButton* pButtonUndo = createButton("buttonCareerUndo", bKept ? tr("Change") : tr("Undo"), pFrame, [this, oldId]()
		{
			if (!_kept.remove(oldId)) {_kept.insert(oldId);}
			updateCareer();
		});
		pButtonUndo->setToolTip(bKept ? tr("Replace this song") : tr("The previous song stays"));
		pGrid->addWidget(pButtonUndo, row, 6);
	}
	QLabel* pLabelStay = createLabel(tr("The finished songs, their stars, and the songs that you have chosen yourself never change."), pFrame, false, true);
	pLabelStay->setWordWrap(true);
	pLayoutFrame->addWidget(pLabelStay);
}

void YargCareerView::addTraining(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress)
{
	const int index = YargCareers::findNextTier(career, progress);
	if (index<0)
	{
		return;
	}
	const size_t tier = size_t(index);
	const YargCareerTraining& training = _rCareers.getTraining(career, tier);
	if (training.isEmpty())
	{
		return;
	}
	const YargCareer::Numbers numbers = _rCareers.getNumbers(career, index);
	BorderFrame* pFrame = new BorderFrame(pLayout->parentWidget());
	pFrame->setObjectName("frameTraining");
	QVBoxLayout* pLayoutFrame = new QVBoxLayout(pFrame);
	pLayoutFrame->setContentsMargins(11, 8, 10, 9);
	pLayout->addWidget(pFrame);
	QHBoxLayout* pLayoutTitle = new QHBoxLayout();
	pLayoutFrame->addLayout(pLayoutTitle);
	QLabel* pLabelTitle = createLabel(tr("Get ready for %1").arg(career.getTierName(tier)), pFrame, true);
	pLabelTitle->setObjectName("labelTraining");
	pLayoutTitle->addWidget(pLabelTitle);
	pLayoutTitle->addWidget(createLabel(QString("%1, %2").arg(getSongsText(numbers.songCount), getTimeText(numbers.length)), pFrame, false, true));
	pLayoutTitle->addStretch(1);
	QStringList families;
	for (const YargCareerTraining::Pattern& item : training.patterns)
	{
		const SongAnalysis::WeakPattern& pattern = item.pattern;
		families << pattern.family;
		BorderFrame* pCard = new BorderFrame(pFrame, COLOR_DRUMS);
		pCard->setObjectName("cardTraining");
		QHBoxLayout* pLayoutCard = new QHBoxLayout(pCard);
		pLayoutCard->setContentsMargins(BorderFrame::EDGE_WIDTH+8, 5, 8, 5);
		pLayoutCard->setSpacing(12);
		PatternView* pView = new PatternView(pCard);
		pView->setPattern(pattern.pattern, pattern.note);
		pLayoutCard->addWidget(pView);
		QVBoxLayout* pLayoutTexts = new QVBoxLayout();
		pLayoutTexts->setSpacing(3);
		pLayoutTexts->addStretch(1);
		QLabel* pLabelName = createLabel(pattern.getName(), pCard, true);
		pLabelName->setWordWrap(true);
		pLayoutTexts->addWidget(pLabelName);
		QLabel* pLabelCount = createLabel(tr("%1 times in this tier. You miss %2 % of its notes today.").arg(item.count).arg(qRound(100*pattern.rate)), pCard);
		pLabelCount->setWordWrap(true);
		pLayoutTexts->addWidget(pLabelCount);
		const SongHistory::Practice* pPractice = _pSongs->findPractice(pattern.family);
		if (pPractice)
		{
			const PatternTraining::Progress& state = _pSongs->getProgress(*pPractice);
			QHBoxLayout* pLayoutBar = new QHBoxLayout();
			Bar* pBar = new Bar(pCard);
			pBar->setValue(state.exerciseCount>0 ? double(state.doneCount)/state.exerciseCount : 0);
			pBar->setFixedWidth(150);
			pLayoutBar->addWidget(pBar);
			pLayoutBar->addWidget(createLabel(tr("%1 of %2 exercises done").arg(state.doneCount).arg(state.exerciseCount), pCard, false, true));
			pLayoutBar->addStretch(1);
			pLayoutTexts->addLayout(pLayoutBar);
		}
		pLayoutTexts->addStretch(1);
		pLayoutCard->addLayout(pLayoutTexts, 1);
		pLayoutCard->addLayout(PatternsWidget::createButtons(_pSongs, pattern.family, "Training", pCard));
		pLayoutFrame->addWidget(pCard);
	}
	if (families.size()>1)
	{
		QPushButton* pButtonAll = createButton("buttonTrainingAll", tr("Practice Everything"), pFrame, [this, families]()
		{
			const QString& error = _pSongs->practiceAll(families);
			if (!error.isEmpty())
			{
				QMessageBox::warning(this, tr("Practice Everything"), error);
			}
		});
		pButtonAll->setIcon(Icons::get(Icons::PLAY));
		pButtonAll->setToolTip(tr("The exercises of these patterns are in the list: the first one which is not done is displayed"));
		pLayoutTitle->addWidget(pButtonAll);
	}

	const auto addSong = [&](const char* szName, const QString& title, const QString& songId, const QString& text)
	{
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
		const QString name = pSong ? pSong->title : QString();
		QHBoxLayout* pLayoutSong = new QHBoxLayout();
		QLabel* pLabel = createRichLabel(QString("<b>%1</b> %2%3").arg(title.toHtmlEscaped(), Songs::toLink(songId, name, name), text.toHtmlEscaped()), pFrame);
		pLabel->setObjectName(szName);
		pLabel->setWordWrap(true);
		Songs::connectLinks(pLabel, [this](const QString& id) {emit _pSongs->signalSongClicked(id);});
		pLayoutSong->addWidget(pLabel, 1);
		pLayoutFrame->addLayout(pLayoutSong);
		return pLayoutSong;
	};
	if (!training.hardest.isEmpty())
	{
		const bool bBars = training.firstBar>0;
		QHBoxLayout* pLayoutSong = addSong("labelTrainingHardest", tr("Hardest song for you:"), training.hardest, ", "+getMissedText(training.hardest)+"."
			+(!bBars ? QString() : " "+(training.bPlayed ? tr("You miss the most at the bars %1 and %2.") : tr("Its hardest pattern is at the bars %1 and %2.")).arg(training.firstBar).arg(training.lastBar)));
		for (bool bPractice : {false, true})
		{
			if (bBars)
			{
				QPushButton* pButton = createButton(bPractice ? "buttonTrainingBarsPractice" : "buttonTrainingBars", bPractice ? tr("Practice") : tr("Show Score"), pFrame,
					[this, bPractice, songId = training.hardest, first = training.firstBar, last = training.lastBar]() {emit _pSongs->signalBars(songId, first, last, bPractice);});
				pButton->setToolTip(tr("Only these bars"));
				pLayoutSong->addWidget(pButton);
			}
		}
	}
	if (!training.fastest.isEmpty())
	{
		addSong("labelTrainingFastest", tr("Fastest song:"), training.fastest, tr(", up to %1 bpm for this technique: %2. In your songs, you play it well up to %3 bpm.").arg(training.speed).arg(TechniqueSpeed::getName(training.technique).toLower()).arg(training.comfort))->itemAt(0)->widget()
			->setToolTip(tr("As sixteenth notes: eighth notes at 200 bpm are 100 bpm here"));
	}
}

void YargCareerView::addTier(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress, size_t index)
{
	const YargCareer::Tier& tier = career.tiers[index];
	const YargCareerProgress::Tier& state = progress.tiers[index];
	const YargCareer::Numbers numbers = _rCareers.getNumbers(career, int(index));
	const bool bEdited = isEdited(progress);
	const bool bLight = !bEdited && !state.bOpen;
	const bool bOpen = tier.id==_openTier;
	BorderFrame* pFrame = new BorderFrame(pLayout->parentWidget());
	pFrame->setObjectName("frameTier");
	QVBoxLayout* pLayoutFrame = new QVBoxLayout(pFrame);
	pLayoutFrame->setContentsMargins(1, 1, 1, 1);
	pLayout->addWidget(pFrame);

	TierButton* pButton = new TierButton(tier.bBonus ? 0 : int(index)+1, bLight, bOpen, pFrame);
	pButton->setObjectName("buttonTier");
	pButton->setAccessibleName(career.getTierName(index));
	connect(pButton, &QAbstractButton::clicked, this, [this, id = tier.id]()
	{
		_openTier = _openTier==id ? QString() : id;
		_bAdding = false;
		_search.clear();
		updateCareer();
	}, Qt::QueuedConnection);
	QHBoxLayout* pLayoutButton = new QHBoxLayout(pButton);
	pLayoutButton->setContentsMargins(TierButton::NUMBER_WIDTH, 8, TierButton::ARROW_WIDTH+4, 8);
	pLayoutButton->setSpacing(14);
	QFont bold = font();
	bold.setBold(true);
	int nameWidth = 0;
	for (size_t i=0; i<career.tiers.size(); ++i) {nameWidth = std::max(nameWidth, QFontMetrics(bold).horizontalAdvance(career.getTierName(i)));}
	const int MAX_NAME_WIDTH = 180;
	QLabel* pLabelName = createLabel(QFontMetrics(bold).elidedText(career.getTierName(index), Qt::ElideRight, MAX_NAME_WIDTH), pButton, true, bLight);
	pLabelName->setObjectName("labelTierName");
	pLabelName->setFixedWidth(std::min(nameWidth, MAX_NAME_WIDTH)+2);
	pLayoutButton->addWidget(pLabelName);
	Dots* pDots = new Dots(pButton);
	pDots->setDrums(numbers.drums);
	pDots->setEnabled(!bLight);
	pLayoutButton->addWidget(pDots);
	const auto addValue = [&](const QString& text, const QString& widest)
	{
		QLabel* pLabel = createRichLabel(text, pButton);
		pLabel->setMinimumWidth(fontMetrics().horizontalAdvance(widest));
		pLabel->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
		pLayoutButton->addWidget(pLabel);
	};
	if (bEdited || bLight)
	{
		QLabel* pLabelSongs = createLabel(QString("%1, %2").arg(getSongsText(numbers.songCount), getTimeText(numbers.length)), pButton, false, true);
		pLabelSongs->setObjectName("labelTierSongs");
		pLayoutButton->addWidget(pLabelSongs);
		pLayoutButton->addStretch(1);
		const int count = career.getUnlockCount(index);
		const QString bonusText = !tier.bBonus ? QString() : career.unlock==YargCareer::STARS ? tr(", its stars do not count") : tr(", its songs do not count");
		QLabel* pLabelOpens = createRichLabel((count==0 ? tr("Open from the beginning") : career.unlock==YargCareer::STARS ? tr("Opens with %1").arg(QString("<b>%1</b> <span style=\"color:%2\">%3</span>").arg(count).arg(COLOR_STARS.name()).arg(STAR))
			: tr("Opens with %1").arg(count==1 ? tr("1 finished song") : tr("<b>%1</b> finished songs").arg(count)))+bonusText, pButton);
		pLabelOpens->setObjectName("labelTierOpens");
		pLabelOpens->setEnabled(!bLight);
		pLayoutButton->addWidget(pLabelOpens);
	}
	else
	{
		QVBoxLayout* pLayoutBar = new QVBoxLayout();
		pLayoutBar->setSpacing(3);
		QLabel* pLabelSongs = createLabel(tr("%1 / %2 songs").arg(state.finishedCount).arg(numbers.songCount), pButton);
		pLabelSongs->setObjectName("labelTierSongs");
		pLayoutBar->addWidget(pLabelSongs);
		Bar* pBar = new Bar(pButton);
		pBar->setValue(numbers.songCount>0 ? double(state.finishedCount)/numbers.songCount : 0);
		pBar->setMaximumWidth(160);
		pLayoutBar->addWidget(pBar);
		pLayoutButton->addLayout(pLayoutBar, 1);
		addValue(getStarsText(QString("<b>%1</b> / %2").arg(state.stars).arg(numbers.songCount*YargCareer::MAX_STARS)), "* 100 / 100");
		addValue(getPercentText(state.percent), "100.0 %");
		addValue(getTimeText(state.playedTime), "59 min");
	}
	for (QWidget* pWidget : pButton->findChildren<QWidget*>()) {pWidget->setAttribute(Qt::WA_TransparentForMouseEvents);}
	pLayoutFrame->addWidget(pButton);
	if (!bOpen)
	{
		return;
	}

	QWidget* pDetails = new QWidget(pFrame);
	WrapLayout* pWrap = new WrapLayout(pDetails);
	QVBoxLayout* pLayoutDetails = new QVBoxLayout();
	pLayoutDetails->setContentsMargins(TierButton::NUMBER_WIDTH, 2, 8, 2);
	pLayoutDetails->addWidget(pDetails);
	const auto addDetail = [&](const QString& name, const QString& value)
	{
		QLabel* pLabel = createRichLabel(QString("%1 <b>%2</b>").arg(name.toHtmlEscaped(), value.toHtmlEscaped()), pDetails);
		pLabel->setContentsMargins(0, 0, 12, 0);
		pWrap->addWidget(pLabel);
	};
	if (!bEdited)
	{
		addDetail(tr("Playing time"), getTimeText(numbers.length));
	}
	addDetail(tr("Songs"), getRangeText(numbers.minLength, numbers.maxLength, getLengthText));
	if (bEdited)
	{
		addDetail(tr("Not played yet"), QString::number(numbers.notPlayedCount));
	}
	addDetail(tr("Tempo"), getRangeText(numbers.minTempo, numbers.maxTempo, [](double value) {return QString::number(qRound(value));}));
	addDetail(tr("Styles"), QString::number(numbers.styles.size()));
	if (bEdited && !career.criteria.getTechniques(YargCareer::WORK_ON).isEmpty())
	{
		addDetail(tr("To work on"), QString::number(numbers.workCount));
	}
	QStringList techniques;
	const int MAX_TECHNIQUES = 3;
	for (int technique : numbers.techniques.mid(0, MAX_TECHNIQUES)) {techniques << SongTechniques::getName(technique);}
	if (!techniques.isEmpty())
	{
		addDetail(tr("Techniques"), techniques.join(", "));
	}
	pLayoutFrame->addLayout(pLayoutDetails);
	addSongs(pLayoutFrame, career, progress, index);
}

void YargCareerView::addSongs(QVBoxLayout* pLayout, const YargCareer& career, const YargCareerProgress& progress, size_t tier)
{
	QWidget* pParent = pLayout->parentWidget();
	const bool bEdited = isEdited(progress);
	const SongHistory::Data& data = _pSongs->getHistory().getData();
	std::map<QString, double> bests;
	for (const SongHistory::Play& play : data.plays)
	{
		const auto it = bests.emplace(play.songId, play.result.percent).first;
		it->second = std::max(it->second, play.result.percent);
	}
	QGridLayout* pGrid = new QGridLayout();
	pGrid->setContentsMargins(9, 0, 9, 4);
	pGrid->setHorizontalSpacing(14);
	pGrid->setVerticalSpacing(3);
	pGrid->setColumnStretch(1, 1);
	pLayout->addLayout(pGrid);
	for (size_t i=0; i<career.tiers[tier].songs.size(); ++i)
	{
		const YargCareer::Song& song = career.tiers[tier].songs[i];
		const YargCareerProgress::Song& state = progress.tiers[tier].songs[i];
		const SongHistory::Song* pSong = data.find(song.songId);
		pGrid->addWidget(new GroupLine(pParent), pGrid->rowCount(), 0, 1, -1);
		const int row = pGrid->rowCount();
		const YargCareerLevels::Level* pLevel = _rCareers.getLevels().find(song.songId);
		const bool bSurprise = bEdited && career.bForMe && pLevel && pLevel->getSurprise()!=0;
		pGrid->addWidget(new Cover(_pSongs, song.songId, pParent), row, 0, bSurprise ? 2 : 1, 1);
		pGrid->addWidget(new SongLink(_pSongs, song, true, pParent), row, 1);
		if (bSurprise)
		{
			const int COLUMNS = 5; // Under the whole line
			const QString& weak = pLevel->weakPoint;
			Tag* pTag = new Tag(pLevel->getSurprise()<0 ? tr("Easier for you than what is written") : weak.isEmpty() ? tr("Harder for you than what is written")
				: tr("Harder for you: %1, %2 times").arg(weak.left(1).toLower()+weak.mid(1)).arg(pLevel->weakCount), pLevel->getSurprise()<0, pParent);
			pTag->setObjectName("labelSongSurprise");
			pGrid->addWidget(pTag, row+1, 1, 1, COLUMNS);
		}
		QHBoxLayout* pLayoutButtons = new QHBoxLayout();
		if (bEdited)
		{
			const auto it = bests.find(song.songId);
			pGrid->addWidget(createLabel(pSong ? pSong->style : tr("Not found"), pParent, false, true), row, 2);
			pGrid->addWidget(createLabel(getLengthText(song.length), pParent), row, 3);
			const QString missed = getMissedText(song.songId);
			QLabel* pLabelResult = createLabel(!missed.isEmpty() ? missed : it==bests.end() ? tr("Not played") : getPercentText(it->second), pParent, false, it==bests.end());
			pLabelResult->setObjectName("labelSongMissed");
			pLabelResult->setToolTip(it!=bests.end() ? tr("Your best: %1").arg(getPercentText(it->second)) : !missed.isEmpty() ? tr("Never played. An estimate, with the patterns of this song that you miss in the other ones") : QString());
			pGrid->addWidget(pLabelResult, row, 4);
			if (career.bForMe && pSong)
			{
				QVBoxLayout* pLayoutWritten = new QVBoxLayout();
				pLayoutWritten->setSpacing(2);
				pLayoutWritten->addWidget(createLabel(tr("written"), pParent, false, true));
				Dots* pDots = new Dots(pParent);
				pDots->setDrums(pSong->drums);
				pLayoutWritten->addWidget(pDots);
				pGrid->addLayout(pLayoutWritten, row, 5);
			}
			QPushButton* pButtonAnother = createButton("buttonAnotherSong", tr("Another One"), pParent, [this, tier, i]()
			{
				if (!_rCareers.replaceSong(_id, tier, i))
				{
					QMessageBox::information(this, tr("Another One"), tr("There is no other song with the criteria of this career."));
				}
			});
			pButtonAnother->setToolTip(tr("Another song for this tier. It stays when the songs are chosen again"));
			pLayoutButtons->addWidget(pButtonAnother);
			QPushButton* pButtonRemove = createButton("buttonRemoveSong", QString(), pParent, [this, tier, i]() {_rCareers.removeSong(_id, tier, i);});
			pButtonRemove->setIcon(Icons::get(Icons::REMOVE));
			pButtonRemove->setToolTip(tr("Remove this song from the career"));
			pButtonRemove->setAccessibleName(pButtonRemove->toolTip());
			pLayoutButtons->addWidget(pButtonRemove);
		}
		else
		{
			pGrid->addWidget(createLabel(getLengthText(song.length), pParent), row, 2);
			pGrid->addWidget(createRichLabel(QString("<span style=\"color:%1\">%2</span>").arg(COLOR_STARS.name(), QString(state.stars, STAR)), pParent), row, 3);
			pGrid->addWidget(createLabel(getPercentText(state.percent), pParent), row, 4);
			pGrid->addWidget(createLabel(state.playCount==0 ? tr("Not played") : state.playCount==1 ? tr("1 time") : tr("%1 times").arg(state.playCount), pParent, false, true), row, 5);
			const QString songId = song.songId;
			pLayoutButtons->addWidget(createButton("buttonCareerScore", tr("Show Score"), pParent, [this, songId]() {emit _pSongs->signalScore(songId);}));
			QPushButton* pButtonPractice = createButton("buttonCareerPractice", tr("Practice"), pParent, [this, songId]() {practice(songId);});
			pButtonPractice->setToolTip(tr("The patterns of this song, and what you miss in it, in the tab Song"));
			pLayoutButtons->addWidget(pButtonPractice);
		}
		pGrid->addLayout(pLayoutButtons, row, 6);
	}
	if (!bEdited)
	{
		return;
	}
	QHBoxLayout* pLayoutEnd = new QHBoxLayout();
	pLayoutEnd->setContentsMargins(9, 0, 9, 8);
	QPushButton* pButtonAdd = createButton("buttonCareerAdd", tr("Add a Song"), pParent, [this]()
	{
		_bAdding = !_bAdding;
		_search.clear();
		updateCareer();
		if (QWidget* pEdit = _pScroll->widget()->findChild<QLineEdit*>("editCareerSong"))
		{
			pEdit->setFocus();
		}
	});
	pButtonAdd->setIcon(Icons::get(Icons::ADD));
	pLayoutEnd->addWidget(pButtonAdd);
	pLayoutEnd->addStretch(1);
	pLayoutEnd->addWidget(createButton("buttonTierRename", tr("Rename..."), pParent, [this, tier]()
	{
		const YargCareer* pCareer = find();
		const QString id = _id;
		bool bOk = false;
		const QString name = pCareer ? QInputDialog::getText(this, tr("Rename"), tr("Name of the tier, empty for the usual one:"), QLineEdit::Normal, pCareer->getTierName(tier), &bOk) : QString();
		if (bOk) {_rCareers.renameTier(id, tier, name);}
	}));
	pLayout->addLayout(pLayoutEnd);
	if (_bAdding)
	{
		addSearch(pLayout, career, tier);
	}
}

void YargCareerView::addSearch(QVBoxLayout* pLayout, const YargCareer& career, size_t tier)
{
	QWidget* pParent = pLayout->parentWidget();
	QVBoxLayout* pLayoutSearch = new QVBoxLayout();
	pLayoutSearch->setContentsMargins(9, 0, 9, 8);
	QLineEdit* pEdit = new QLineEdit(_search, pParent);
	pEdit->setObjectName("editCareerSong");
	pEdit->setPlaceholderText(tr("Title or artist..."));
	pEdit->setClearButtonEnabled(true);
	pLayoutSearch->addWidget(pEdit);
	SongCards* pResults = new SongCards(_pSongs, MAX_RESULTS, pParent);
	pResults->setObjectName("careerResults");
	pLayoutSearch->addWidget(pResults);
	pLayout->addLayout(pLayoutSearch);
	const auto search = [this, pResults, career](const QString& text)
	{
		_search = text;
		std::vector<SongCards::Card> cards;
		for (const SongAnalysis::Song& song : _pSongs->searchSongs(text))
		{
			if (!career.contains(song.pSong->id)) {cards.push_back(SongCards::createCard(song));}
		}
		pResults->setCards(cards, tr("No other song with this text."));
		pResults->setVisible(!text.simplified().isEmpty());
	};
	connect(pEdit, &QLineEdit::textChanged, pResults, search);
	connect(pResults, &SongCards::signalAdd, this, [this, tier](const QString& songId, QPushButton*)
	{
		if (!_rCareers.addSong(_id, tier, songId))
		{
			QMessageBox::information(this, tr("Add a Song"), tr("YARG can not find this song: its files are not in the folders of YARG."));
		}
	}, Qt::QueuedConnection);
	search(_search);
}
