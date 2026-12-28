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

#include "ProposalBanner.h"
#include "Icons.h"

#include <QtCore/QTimer>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const int WAIT(600);		///< In ms
	const int MAX_LINES(12);

	/// As high as its text, until a limit
	class TextArea : public QScrollArea
	{
	public:
		explicit TextArea(QWidget* pParent): QScrollArea(pParent)
		{
			setFrameShape(QFrame::NoFrame);
			setWidgetResizable(true);
			setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
			setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
		}

		void updateHeight()
		{
			const int height = std::max(0, widget()->heightForWidth(std::max(1, width()))); // Negative without a text
			const int maxHeight = MAX_LINES*fontMetrics().lineSpacing();
			setVerticalScrollBarPolicy(height>maxHeight ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
			setFixedHeight(std::min(height, maxHeight));
		}

	protected:
		virtual void resizeEvent(QResizeEvent* pEvent)
		{
			QScrollArea::resizeEvent(pEvent);
			updateHeight();
		}
	};
}

ProposalBanner::ProposalBanner(QWidget* pParent): QFrame(pParent)
{
	setObjectName("groupProposal");
	setAutoFillBackground(true);
	setBackgroundRole(QPalette::AlternateBase);
	setFrameShape(QFrame::StyledPanel);
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	QHBoxLayout* pLayout = new QHBoxLayout(this);
	QLabel* pIcon = new QLabel(this);
	pIcon->setPixmap(Icons::get(Icons::ASSISTANT).pixmap(24, 24));
	pLayout->addWidget(pIcon, 0, Qt::AlignTop);

	QVBoxLayout* pTexts = new QVBoxLayout;
	pTexts->setSpacing(2);
	_pLabelTitle = new QLabel(this);
	_pLabelTitle->setObjectName("labelProposalTitle");
	_pLabelTitle->setTextFormat(Qt::PlainText);
	_pLabelTitle->setWordWrap(true);
	QFont titleFont = _pLabelTitle->font();
	titleFont.setBold(true);
	_pLabelTitle->setFont(titleFont);
	pTexts->addWidget(_pLabelTitle);
	_pLabel = new QLabel(this);
	_pLabel->setObjectName("labelProposal");
	_pLabel->setTextFormat(Qt::RichText);
	_pLabel->setWordWrap(true);
	_pLabel->setOpenExternalLinks(false);
	TextArea* pArea = new TextArea(this);
	pArea->setObjectName("scrollAreaProposal");
	pArea->setWidget(_pLabel);
	_pLabel->setAutoFillBackground(false); // The color of the banner
	pArea->viewport()->setAutoFillBackground(false);
	pTexts->addWidget(pArea);
	pLayout->addLayout(pTexts, 1);

	_pButtons = new QWidget(this);
	QHBoxLayout* pChoice = new QHBoxLayout(_pButtons);
	pChoice->setContentsMargins(0, 0, 0, 0);
	QPushButton* pButtonApply = new QPushButton(tr("Apply"), this);
	pButtonApply->setObjectName("buttonApplyProposal");
	pButtonApply->setToolTip(tr("Edit > Undo cancels the changes of a slot"));
	QPushButton* pButtonReject = new QPushButton(tr("Do Not Change"), this);
	pButtonReject->setObjectName("buttonRejectProposal");
	connect(pButtonApply, &QPushButton::clicked, this, [this]() {emit signalAnswered(true);});
	connect(pButtonReject, &QPushButton::clicked, this, [this]() {emit signalAnswered(false);});
	pChoice->addWidget(pButtonApply);
	pChoice->addWidget(pButtonReject);
	pLayout->addWidget(_pButtons, 0, Qt::AlignVCenter);
	hide();
}

ProposalBanner::~ProposalBanner()
{
}

void ProposalBanner::show(const QString& title, const QString& text, bool bWait)
{
	if (bWait)
	{
		_pButtons->setEnabled(false);
		QTimer::singleShot(WAIT, _pButtons, [this]() {_pButtons->setEnabled(true);});
	}
	_pLabelTitle->setText(title);
	_pLabel->setText(text);
	setVisible(true);
	static_cast<TextArea*>(_pLabel->parentWidget()->parentWidget())->updateHeight();
}
