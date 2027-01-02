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

#include "YargCareersWidget.h"

#include "BorderFrame.h"
#include "GroupFrame.h"
#include "Icons.h"
#include "Songs.h"
#include "ToggleSwitch.h"
#include "YargCareerCriteriaWidget.h"
#include "YargCareerNewWidget.h"
#include "YargCareerParts.h"
#include "YargCareerView.h"
#include "YargCareers.h"

#include <QtWidgets/QGridLayout>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStackedWidget>

using namespace YargCareerParts;

namespace
{
	enum Column
	{
		COLUMN_NAME,
		COLUMN_SONGS,
		COLUMN_DIFFICULTY,
		COLUMN_PROGRESS,
		COLUMN_YARG,
		COLUMN_COUNT
	};
	const int STRETCHES[COLUMN_COUNT] = {5, 2, 3, 5, 0};
	const int YARG_WIDTH = 60;

	/// The same columns in all the rows, whatever their texts
	QWidget* createCell(QGridLayout* pLayout, int column, QWidget* pParent)
	{
		QWidget* pCell = new QWidget(pParent);
		QVBoxLayout* pLayoutCell = new QVBoxLayout(pCell);
		pLayoutCell->setContentsMargins(0, 0, 0, 0);
		pLayoutCell->setSpacing(3);
		pLayout->setColumnStretch(column, STRETCHES[column]);
		if (column==COLUMN_YARG)
		{
			pCell->setFixedWidth(YARG_WIDTH);
		}
		else
		{
			pCell->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
		}
		pLayout->addWidget(pCell, 0, column, Qt::AlignVCenter);
		return pCell;
	}
}

YargCareersWidget::YargCareersWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_rCareers(pSongs->getYargCareers()),
	_bUpdating(false),
	_pPages(new QStackedWidget(this))
{
	setObjectName("yargCareers");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 6, 0, 4);
	pLayout->addWidget(_pPages);
	_pPages->addWidget(createList());
	_pView = new YargCareerView(_pSongs, this);
	_pPages->addWidget(_pView);
	_pCriteria = new YargCareerCriteriaWidget(_pSongs, this);
	_pPages->addWidget(_pCriteria);
	_pNew = new YargCareerNewWidget(_pSongs, this);
	_pPages->addWidget(_pNew);
	connect(_pNew, &YargCareerNewWidget::signalCancelled, this, [this]() {showPage(PAGE_LIST);});
	connect(_pNew, &YargCareerNewWidget::signalAccepted, this, [this]()
	{
		QString error;
		const QString& id = _rCareers.create(_pNew->getTheme(), &error);
		if (id.isEmpty())
		{
			QMessageBox::information(this, tr("New Career"), error);
			return;
		}
		showCareer(id);
	});
	connect(_pView, &YargCareerView::signalClosed, this, [this]() {showPage(PAGE_LIST);});
	connect(_pView, &YargCareerView::signalCriteria, this, [this]()
	{
		if (const YargCareer* pCareer = _pView->find())
		{
			_pCriteria->setCareer(*pCareer);
			showPage(PAGE_CRITERIA);
		}
	});
	connect(_pCriteria, &YargCareerCriteriaWidget::signalCancelled, this, [this]() {showPage(PAGE_CAREER);});
	connect(_pCriteria, &YargCareerCriteriaWidget::signalAccepted, this, [this]()
	{
		if (const YargCareer* pCareer = _pView->find())
		{
			YargCareer career = *pCareer;
			career.criteria = _pCriteria->getCriteria();
			_rCareers.choose(career);
		}
		showPage(PAGE_CAREER);
	});
	connect(&_rCareers, &YargCareers::signalChanged, this, &YargCareersWidget::updatePage);
	connect(_pSongs, &Songs::signalChanged, this, &YargCareersWidget::updatePage);
}

QWidget* YargCareersWidget::createList()
{
	QWidget* pPage = new QWidget(this);
	QVBoxLayout* pLayout = new QVBoxLayout(pPage);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	GroupFrame::add(pLayout, "frameCareers")->addLayout(pLayoutButtons);
	const auto addButton = [&](const char* szName, const QString& text, const std::function<void()>& onClicked)
	{
		QPushButton* pButton = new QPushButton(text, pPage);
		pButton->setObjectName(szName);
		connect(pButton, &QPushButton::clicked, this, onClicked);
		pLayoutButtons->addWidget(pButton);
		return pButton;
	};
	QPushButton* pButtonNew = addButton("buttonNewCareer", tr("New Career..."), [this]()
	{
		if (_rCareers.createChooser(YargCareer::Criteria(), false).getCount()==0)
		{
			QMessageBox::information(this, tr("New Career"), tr("eProDrums does not know the songs of YARG yet: look at the tab Songs."));
			return;
		}
		_pNew->updateChoices();
		showPage(PAGE_NEW);
	});
	pButtonNew->setIcon(Icons::get(Icons::ADD));
	pButtonNew->setToolTip(tr("With all your songs, the years, a style, an artist or a setlist"));
	_pButtonDuplicate = addButton("buttonDuplicateCareer", tr("Duplicate"), [this]() {_rCareers.duplicate(getSelected());});
	_pButtonRename = addButton("buttonRenameCareer", tr("Rename..."), [this]()
	{
		const YargCareer* pCareer = _rCareers.find(getSelected());
		const QString id = getSelected();
		bool bOk = false;
		const QString name = pCareer ? QInputDialog::getText(this, tr("Rename"), tr("Name of the career:"), QLineEdit::Normal, pCareer->name, &bOk) : QString();
		if (bOk) {_rCareers.rename(id, name);}
	});
	_pButtonDelete = addButton("buttonDeleteCareer", tr("Delete"), [this]()
	{
		const YargCareer* pCareer = _rCareers.find(getSelected());
		if (!pCareer)
		{
			return;
		}
		const QString id = pCareer->id;
		const QString text = pCareer->edition.isEmpty() ? tr("Delete the career \"%1\"?") : tr("Delete the career \"%1\", also in YARG? Close YARG before.");
		if (QMessageBox::question(this, tr("Delete"), text.arg(pCareer->name))==QMessageBox::Yes)
		{
			const QString& error = _rCareers.remove(id);
			if (!error.isEmpty())
			{
				QMessageBox::warning(this, tr("Delete"), error);
			}
		}
	});
	pLayoutButtons->addStretch(1);
	_pButtonOpen = addButton("buttonOpenCareer", tr("Open"), [this]() {showCareer(getSelected());});

	QVBoxLayout* pLayoutList = GroupFrame::add(pLayout, "frameCareerList", QString(), 1);
	_pHeader = new QWidget(pPage);
	_pHeader->setObjectName("headerCareers");
	QGridLayout* pLayoutHeader = new QGridLayout(_pHeader);
	pLayoutHeader->setContentsMargins(14, 0, 12, 0);
	const QStringList titles = {tr("Career"), tr("Songs"), tr("Difficulty"), tr("Progress in YARG"), tr("In YARG")};
	for (int i=0; i<COLUMN_COUNT; ++i)
	{
		QWidget* pCell = createCell(pLayoutHeader, i, _pHeader);
		pCell->layout()->addWidget(createLabel(titles[i], pCell, false, true));
	}
	pLayoutList->addWidget(_pHeader);
	_pLabelEmpty = createLabel(tr("No career yet.\n\nA career is a way through your songs, in tiers from the easiest to the hardest: YARG 0.16 opens the next tier when you have enough stars.\n\nClick on New Career...: eProDrums chooses the songs, and you change what you want."), pPage);
	_pLabelEmpty->setObjectName("labelNoCareer");
	_pLabelEmpty->setWordWrap(true);
	_pLabelEmpty->setAlignment(Qt::AlignCenter);
	_pLabelEmpty->setContentsMargins(40, 0, 40, 0);
	pLayoutList->addWidget(_pLabelEmpty, 1);
	_pList = new QListWidget(pPage);
	_pList->setObjectName("listCareers");
	_pList->setFrameShape(QFrame::NoFrame);
	_pList->setSpacing(2);
	_pList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
	_pList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	connect(_pList, &QListWidget::currentRowChanged, this, &YargCareersWidget::updateButtons);
	connect(_pList, &QListWidget::itemActivated, this, [this]() {showCareer(getSelected());}, Qt::QueuedConnection);
	pLayoutList->addWidget(_pList, 1);

	_pLabelNotice = createNotice("labelCareersNotice", pPage);
	_pLabelNotice->setTextFormat(Qt::RichText);
	_pLabelNotice->setText(tr("Close YARG before you change <b>In YARG</b>, then start it again. A career removed from YARG stays here, and its stars come back if you put it there again."));
	pLayout->addWidget(_pLabelNotice);
	return pPage;
}

QWidget* YargCareersWidget::createRow(const YargCareer& career)
{
	const YargCareer::Numbers numbers = _rCareers.getNumbers(career);
	const YargCareerProgress& progress = _rCareers.getProgress(career);
	const bool bInYarg = !career.edition.isEmpty();
	BorderFrame* pRow = new BorderFrame(nullptr, bInYarg ? QColor(26, 138, 58) : QColor(150, 150, 150));
	pRow->setObjectName("rowCareer");
	QGridLayout* pLayout = new QGridLayout(pRow);
	pLayout->setContentsMargins(BorderFrame::EDGE_WIDTH+10, 7, 12, 7);
	const auto add = [](QWidget* pCell, const QString& text, bool bBold=false, bool bLight=false)
	{
		QLabel* pLabel = createLabel(text, pCell, bBold, bLight);
		pCell->layout()->addWidget(pLabel);
		return pLabel;
	};
	QWidget* pName = createCell(pLayout, COLUMN_NAME, pRow);
	QLabel* pLabelName = new ElidedLabel(career.name, false, pName);
	pLabelName->setObjectName("labelCareerName");
	QFont bold = pLabelName->font();
	bold.setBold(true);
	pLabelName->setFont(bold);
	pName->layout()->addWidget(pLabelName);
	const QStringList criteria = career.criteria.getTexts();
	const int tierCount = int(career.tiers.size());
	const QString text = (tierCount==1 ? tr("1 tier") : tr("%1 tiers").arg(tierCount))+", "+(criteria.isEmpty() ? tr("all the styles") : criteria.join(", "));
	pName->layout()->addWidget(new ElidedLabel(text, true, pName));

	QWidget* pSongs = createCell(pLayout, COLUMN_SONGS, pRow);
	add(pSongs, getSongsText(numbers.songCount));
	add(pSongs, getTimeText(numbers.length), false, true);

	QWidget* pDifficulty = createCell(pLayout, COLUMN_DIFFICULTY, pRow);
	QGridLayout* pLayoutDots = new QGridLayout();
	pLayoutDots->setVerticalSpacing(3);
	pLayoutDots->setColumnStretch(2, 1);
	for (int i=0; i<2; ++i)
	{
		Dots* pDots = new Dots(pDifficulty);
		pDots->setDrums(i==0 ? career.firstDrums : career.lastDrums);
		pLayoutDots->addWidget(createLabel(i==0 ? tr("from") : tr("to"), pDifficulty, false, true), i, 0);
		pLayoutDots->addWidget(pDots, i, 1);
	}
	static_cast<QVBoxLayout*>(pDifficulty->layout())->addLayout(pLayoutDots);

	QWidget* pProgress = createCell(pLayout, COLUMN_PROGRESS, pRow);
	if (progress.isStarted())
	{
		QLabel* pLabel = add(pProgress, QString());
		pLabel->setTextFormat(Qt::RichText);
		pLabel->setText(tr("%1 / %2 songs").arg(progress.finishedCount).arg(numbers.songCount)+QString("&nbsp;&nbsp; <span style=\"color:%1\">%2</span> %3 / %4").arg(COLOR_STARS.name()).arg(QChar(0x2605)).arg(progress.stars).arg(numbers.songCount*YargCareer::MAX_STARS));
		pLabel->setObjectName("labelCareerProgress");
		Bar* pBar = new Bar(pProgress);
		pBar->setValue(numbers.songCount>0 ? double(progress.finishedCount)/numbers.songCount : 0);
		pBar->setMaximumWidth(220);
		pProgress->layout()->addWidget(pBar);
		if (!bInYarg)
		{
			add(pProgress, progress.finishedCount>=numbers.songCount ? tr("Finished, removed from YARG") : tr("Removed from YARG"), false, true);
		}
	}
	else
	{
		add(pProgress, bInYarg ? tr("Not played yet") : tr("Not in YARG"), false, true)->setObjectName("labelCareerProgress");
	}
	if (!_rCareers.isUpToDate(career))
	{
		add(pProgress, tr("YARG does not have the last changes"), true)->setObjectName("labelCareerOutdated");
	}

	QWidget* pYarg = createCell(pLayout, COLUMN_YARG, pRow);
	ToggleSwitch* pSwitch = new ToggleSwitch(pYarg);
	pSwitch->setObjectName("switchInYarg");
	pSwitch->setAccessibleName(tr("%1 in YARG").arg(career.name));
	pSwitch->setChecked(bInYarg);
	pYarg->layout()->addWidget(pSwitch);
	connect(pSwitch, &QAbstractButton::clicked, this, [this, id = career.id](bool state)
	{
		const QString& error = _rCareers.setInYarg(id, state);
		if (!error.isEmpty())
		{
			updateList();
			QMessageBox::warning(this, tr("In YARG"), error);
		}
	}, Qt::QueuedConnection);
	return pRow;
}

void YargCareersWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	updatePage();
}

YargCareersWidget::Page YargCareersWidget::getPage() const {return Page(_pPages->currentIndex());}

void YargCareersWidget::showPage(Page page)
{
	_pPages->setCurrentIndex(page);
	updatePage();
}

void YargCareersWidget::showCareer(const QString& id)
{
	if (_rCareers.find(id))
	{
		_pView->setCareer(id);
		_pPages->setCurrentIndex(PAGE_CAREER);
		updateList(); // The same one is selected
		for (int i=0; i<_pList->count(); ++i)
		{
			if (_pList->item(i)->data(Qt::UserRole).toString()==id) {_pList->setCurrentRow(i);}
		}
	}
}

void YargCareersWidget::updatePage()
{
	if (!isVisible())
	{
		return;
	}
	if ((getPage()==PAGE_CAREER || getPage()==PAGE_CRITERIA) && !_pView->find()) // Removed by an assistant
	{
		_pPages->setCurrentIndex(PAGE_LIST);
	}
	if (getPage()==PAGE_LIST)
	{
		updateList();
	}
	else if (getPage()==PAGE_CAREER)
	{
		_pView->updateCareer();
	}
}

QString YargCareersWidget::getSelected() const {return _pList->currentItem() ? _pList->currentItem()->data(Qt::UserRole).toString() : QString();}

void YargCareersWidget::updateList()
{
	const QString selected = getSelected();
	const std::vector<YargCareer>& careers = _rCareers.getCareers();
	int current = careers.empty() ? -1 : std::min(std::max(0, _pList->currentRow()), int(careers.size())-1);
	_bUpdating = true;
	_pList->clear();
	for (size_t i=0; i<careers.size(); ++i)
	{
		QListWidgetItem* pItem = new QListWidgetItem(_pList);
		QWidget* pRow = createRow(careers[i]);
		pItem->setData(Qt::UserRole, careers[i].id);
		pItem->setData(Qt::AccessibleTextRole, careers[i].name);
		pItem->setSizeHint(QSize(0, pRow->sizeHint().height()));
		_pList->setItemWidget(pItem, pRow);
		current = careers[i].id==selected ? int(i) : current;
	}
	_bUpdating = false;
	_pList->setCurrentRow(current);
	_pList->setVisible(!careers.empty());
	_pHeader->setVisible(!careers.empty());
	_pLabelEmpty->setVisible(careers.empty());
	_pLabelNotice->setVisible(!careers.empty());
	updateButtons();
}

void YargCareersWidget::updateButtons()
{
	if (!_bUpdating)
	{
		for (QPushButton* pButton : {_pButtonDuplicate, _pButtonRename, _pButtonDelete, _pButtonOpen}) {pButton->setEnabled(_pList->currentItem());}
	}
}
