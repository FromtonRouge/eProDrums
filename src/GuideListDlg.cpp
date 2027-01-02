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
#include "GuideListDlg.h"
#include "Icons.h"

#include <QtGui/QKeyEvent>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QVBoxLayout>

namespace
{
	const int INDEX_ROLE = Qt::UserRole;
	const int TITLE_WIDTH = 320;
}

GuideListDlg::GuideListDlg(const Guide::Documents& provided, const Guide::Documents& saved, QWidget* pParent): QDialog(pParent),
	_documents(provided),
	_pEditSearch(new QLineEdit(this)),
	_pTree(new QTreeWidget(this)),
	_pLabelCount(new QLabel(this)),
	_pLabelDetails(new QLabel(this)),
	_pButtonStart(new QPushButton(Icons::get(Icons::PLAY), tr("Show This Guide"), this))
{
	for (Guide::Document document : saved)
	{
		document.category = tr("My guides");
		_documents.push_back(document);
	}
	setObjectName("dialogGuides");
	setWindowTitle(tr("Guides"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);

	_pEditSearch->setObjectName("editGuideSearch");
	_pEditSearch->setPlaceholderText(tr("Search: double hits, hi-hat, tempo, setlist..."));
	_pEditSearch->setClearButtonEnabled(true);
	_pEditSearch->installEventFilter(this);
	_pTree->installEventFilter(this);
	_pLabelCount->setObjectName("labelGuideCount");
	QHBoxLayout* pSearch = new QHBoxLayout;
	pSearch->addWidget(_pEditSearch, 1);
	pSearch->addWidget(_pLabelCount);
	pLayout->addLayout(pSearch);

	_pTree->setObjectName("treeGuides");
	_pTree->setColumnCount(2);
	_pTree->setHeaderHidden(true);
	_pTree->setUniformRowHeights(true);
	_pTree->setAllColumnsShowFocus(true);
	_pTree->setIndentation(14);
	_pTree->header()->setStretchLastSection(true);
	_pTree->setColumnWidth(0, TITLE_WIDTH);
	pLayout->addWidget(_pTree, 1);

	// What the selected guide shows, before it is started
	_pLabelDetails->setObjectName("labelGuideDetails");
	_pLabelDetails->setWordWrap(true);
	_pLabelDetails->setTextFormat(Qt::RichText);
	_pLabelDetails->setAlignment(Qt::AlignLeft|Qt::AlignTop);
	_pLabelDetails->setMinimumHeight(4*fontMetrics().lineSpacing());
	pLayout->addWidget(_pLabelDetails);

	_pButtonStart->setObjectName("buttonStartGuide");
	_pButtonStart->setDefault(true);
	QPushButton* pButtonClose = new QPushButton(tr("Close"), this);
	pButtonClose->setAutoDefault(false);
	QHBoxLayout* pButtons = new QHBoxLayout;
	pButtons->addStretch(1);
	pButtons->addWidget(_pButtonStart);
	pButtons->addWidget(pButtonClose);
	pLayout->addLayout(pButtons);

	connect(_pEditSearch, &QLineEdit::textChanged, this, &GuideListDlg::update);
	connect(_pTree, &QTreeWidget::currentItemChanged, this, &GuideListDlg::updateDetails);
	connect(_pTree, &QTreeWidget::itemActivated, this, &GuideListDlg::startCurrent);
	connect(_pButtonStart, &QPushButton::clicked, this, &GuideListDlg::startCurrent);
	connect(pButtonClose, &QPushButton::clicked, this, &QDialog::reject);
	update();
	_pEditSearch->setFocus();
	resize(860, 620);
}

void GuideListDlg::setSearch(const QString& text)
{
	_pEditSearch->setText(text);
}

QTreeWidgetItem* GuideListDlg::addGuide(QTreeWidgetItem* pParent, int index, const QString& detail)
{
	const Guide::Document& document = _documents[size_t(index)];
	QTreeWidgetItem* pItem = new QTreeWidgetItem({document.title, detail});
	pItem->setIcon(0, document.getIcon());
	pItem->setForeground(1, palette().brush(QPalette::PlaceholderText));
	pItem->setToolTip(1, detail);
	pItem->setData(0, INDEX_ROLE, index);
	pParent ? pParent->addChild(pItem) : _pTree->addTopLevelItem(pItem);
	return pItem;
}

void GuideListDlg::update()
{
	_pTree->clear();
	const QString text = _pEditSearch->text().simplified();
	QTreeWidgetItem* pFirst = nullptr;
	int count = 0;
	if (text.isEmpty())
	{
		// By category, in the order of the guides
		QTreeWidgetItem* pCategory = nullptr;
		for (size_t i=0; i<_documents.size(); ++i)
		{
			const Guide::Document& document = _documents[i];
			if (!pCategory || pCategory->text(0)!=document.category)
			{
				pCategory = new QTreeWidgetItem(_pTree, {document.category});
				QFont font = pCategory->font(0);
				font.setBold(true);
				pCategory->setFont(0, font);
				pCategory->setFlags(Qt::ItemIsEnabled);
				pCategory->setFirstColumnSpanned(true);
				pCategory->setData(0, INDEX_ROLE, -1);
			}
			QTreeWidgetItem* pItem = addGuide(pCategory, int(i), document.description);
			pFirst = pFirst ? pFirst : pItem;
			++count;
		}
		_pTree->expandAll();
	}
	else
	{
		// The nearest guides first, with the step which has the words when the title and the description do not
		for (const Guide::Found& found : Guide::search(_documents, text))
		{
			const Guide::Document& document = _documents[size_t(found.index)];
			QString detail = document.description;
			if (found.step>=0)
			{
				const QString title = document.steps[size_t(found.step)].title;
				detail = title.isEmpty() ? tr("Step %1").arg(found.step+1) : tr("Step %1: %2").arg(found.step+1).arg(title);
			}
			QTreeWidgetItem* pItem = addGuide(nullptr, found.index, detail);
			pFirst = pFirst ? pFirst : pItem;
			++count;
		}
	}
	_pTree->setRootIsDecorated(text.isEmpty());
	_pTree->setCurrentItem(pFirst);
	_pLabelCount->setText(count==0 ? tr("No guide with these words") : count==1 ? tr("1 guide") : tr("%1 guides").arg(count));
	if (pFirst)
	{
		_pTree->scrollToTop();
	}
	updateDetails();
}

int GuideListDlg::getCurrent() const
{
	const QTreeWidgetItem* pItem = _pTree->currentItem();
	return pItem ? pItem->data(0, INDEX_ROLE).toInt() : -1;
}

void GuideListDlg::updateDetails()
{
	const int index = getCurrent();
	_pButtonStart->setEnabled(index>=0);
	QString html;
	if (index>=0)
	{
		const Guide::Document& document = _documents[size_t(index)];
		QStringList steps;
		for (const Guide::Step& step : document.steps)
		{
			if (!step.title.isEmpty() && !steps.contains(step.title.toHtmlEscaped()))
			{
				steps << step.title.toHtmlEscaped();
			}
		}
		html = QString("<b>%1</b>%2<br>%3").arg(document.title.toHtmlEscaped(), document.description.isEmpty() ? QString() : ": "+document.description.toHtmlEscaped(), steps.join(QString(" %1 ").arg(QChar(0x203a))));
	}
	else if (!_pTree->topLevelItemCount())
	{
		html = tr("Try one word only, or look for it in the help: menu <b>?</b>, <b>Help</b>.");
	}
	_pLabelDetails->setText(html);
}

void GuideListDlg::startCurrent()
{
	const int index = getCurrent();
	if (index>=0)
	{
		_document = _documents[size_t(index)];
		accept();
	}
}

bool GuideListDlg::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	if (pEvent->type()==QEvent::KeyPress)
	{
		const int key = static_cast<QKeyEvent*>(pEvent)->key();
		if (key==Qt::Key_Down || key==Qt::Key_Up)
		{
			QTreeWidgetItem* pItem = _pTree->currentItem();
			do
			{
				pItem = key==Qt::Key_Down ? _pTree->itemBelow(pItem) : _pTree->itemAbove(pItem);
			}
			while (pItem && pItem->data(0, INDEX_ROLE).toInt()<0);
			if (pItem)
			{
				_pTree->setCurrentItem(pItem);
			}
			return true;
		}
		const bool bEnds = pWatched==_pTree && (key==Qt::Key_Home || key==Qt::Key_End); // In the search, they move in the text
		if (key==Qt::Key_PageDown || key==Qt::Key_PageUp || bEnds)
		{
			_pTree->removeEventFilter(this);
			QApplication::sendEvent(_pTree, pEvent);
			_pTree->installEventFilter(this);
			QTreeWidgetItem* pItem = _pTree->currentItem();
			if (pItem && getCurrent()<0 && _pTree->itemBelow(pItem))
			{
				_pTree->setCurrentItem(_pTree->itemBelow(pItem));
			}
			return true;
		}
	}
	return QDialog::eventFilter(pWatched, pEvent);
}
