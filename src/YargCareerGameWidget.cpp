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

#include "YargCareerGameWidget.h"

#include "GroupFrame.h"
#include "SongCovers.h"
#include "Songs.h"
#include "ToggleSwitch.h"
#include "WrapLayout.h"
#include "YargCareerParts.h"
#include "YargCareers.h"

#include <QtCore/QEvent>
#include <QtCore/QStandardPaths>
#include <QtGui/QPainter>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>

using namespace YargCareerParts;

namespace
{
	const int NAME_WIDTH = 130;
	const int PLACE_WIDTH = 150;
	const int MAX_MESSAGE = 200; // YARG has a small window for it

	/// As the window of YARG, whatever the theme
	class Dialog : public QWidget
	{
	public:
		using QWidget::QWidget;

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setBrush(QColor(12, 20, 36));
			painter.setPen(QColor(44, 92, 160));
			painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
		}
	};
}

/// One tier: a click selects it
class YargCareerGameWidget::Row : public QWidget
{
public:
	Row(int tier, int number, QWidget* pParent):QWidget(pParent), tier(tier), _number(number) {}

	const int	tier;			///< -1 for the whole career
	QLabel*		pName = nullptr;
	QLineEdit*	pMessage = nullptr;
	QComboBox*	pVenue = nullptr;
	bool		bSelected = false;
	std::function<void()>	onSelected;

	static const int NUMBER_WIDTH = 42;

protected:
	void mousePressEvent(QMouseEvent*) override {onSelected();}

	void paintEvent(QPaintEvent*) override
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		QColor color = bSelected ? palette().color(QPalette::Highlight) : palette().color(QPalette::WindowText);
		color.setAlphaF(bSelected ? 0.18f : 0.03f);
		painter.setPen(Qt::NoPen);
		painter.setBrush(color);
		painter.drawRoundedRect(rect(), 4, 4);
		if (tier>=0) {drawNumber(painter, QRectF(10, height()/2.-11, 22, 22), _number, font());}
	}

private:
	int _number;
};

/// The picture of a tier, as it is written for YARG
class YargCareerGameWidget::Picture : public QWidget
{
public:
	Picture(Songs* pSongs, int width, QWidget* pParent):QWidget(pParent), _pSongs(pSongs)
	{
		setFixedSize(width, width*YargCareerPictures::HEIGHT/YargCareerPictures::WIDTH);
		connect(&pSongs->getCovers(), &SongCovers::signalLoaded, this, [this]() {update();});
	}

	/// @param own Picture of the user, can be null
	void set(const QStringList& paths, const QString& title, const QImage& own)
	{
		_paths = paths;
		_title = title;
		_own = own;
		update();
	}

protected:
	void paintEvent(QPaintEvent*) override
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		if (!_own.isNull())
		{
			painter.drawImage(rect(), _own);
			return;
		}
		const int COVER_SIZE = 160;
		std::vector<QImage> covers;
		for (const QString& path : _paths) {covers.push_back(_pSongs->getCovers().get(path, COVER_SIZE).toImage());}
		YargCareerPictures::draw(painter, rect(), covers, _title);
	}

private:
	Songs*		_pSongs;
	QStringList	_paths;
	QString		_title;
	QImage		_own;
};

YargCareerGameWidget::YargCareerGameWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_rCareers(pSongs->getYargCareers()),
	_selected(-1),
	_pRows(nullptr)
{
	setObjectName("careerGame");
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 4, 0);
	pLayout->addWidget(createLabel(tr("What YARG shows"), this, true));
	QWidget* pSwitches = new QWidget(this);
	WrapLayout* pWrap = new WrapLayout(pSwitches);
	pWrap->setContentsMargins(0, 0, 0, 0);
	const QStringList TEXTS = {tr("Pictures"), tr("Message when a tier opens"), tr("Bigger places at the end")};
	const QStringList TIPS = {tr("Behind the career in the menu of YARG, and with the message when a tier opens"), tr("YARG shows it with the name TIER UNLOCKED"),
		tr("The places are downloaded by YARG. Without them, the songs are played where you usually play")};
	const char* const NAMES[] = {"switchCareerPictures", "switchCareerMessages", "switchCareerVenues"};
	for (int i=0; i<3; ++i)
	{
		QWidget* pCell = new QWidget(pSwitches);
		QHBoxLayout* pLayoutCell = new QHBoxLayout(pCell);
		pLayoutCell->setContentsMargins(0, 2, 16, 2);
		_pSwitches[i] = new ToggleSwitch(pCell);
		_pSwitches[i]->setObjectName(NAMES[i]);
		_pSwitches[i]->setAccessibleName(TEXTS[i]);
		pCell->setToolTip(TIPS[i]);
		connect(_pSwitches[i], &QAbstractButton::clicked, this, [this, i](bool state)
		{
			edit([i, state](YargCareer& rCareer) {(i==0 ? rCareer.bPictures : i==1 ? rCareer.bMessages : rCareer.bVenues) = state;});
		});
		pLayoutCell->addWidget(_pSwitches[i]);
		pLayoutCell->addWidget(createLabel(TEXTS[i], pCell));
		pWrap->addWidget(pCell);
	}
	pLayout->addWidget(pSwitches);
	pLayout->addSpacing(4);

	// The rows are there
	QHBoxLayout* pLayoutPreview = new QHBoxLayout();
	pLayoutPreview->setSpacing(24);
	QVBoxLayout* pLayoutPicture = new QVBoxLayout();
	pLayoutPicture->setSpacing(8);
	_pLabelPicture = ElidedLabel::createTitle("labelGamePicture", this);
	_pLabelPicture->setSizePolicy(_pLabelPicture->sizePolicy().horizontalPolicy(), QSizePolicy::Fixed);
	pLayoutPicture->addWidget(_pLabelPicture);
	_pPicture = new Picture(_pSongs, 260, this);
	_pPicture->setObjectName("gamePicture");
	pLayoutPicture->addWidget(_pPicture);
	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	_pButtonPicture = new QPushButton(tr("Choose a Picture..."), this);
	_pButtonPicture->setObjectName("buttonChoosePicture");
	connect(_pButtonPicture, &QPushButton::clicked, this, &YargCareerGameWidget::choosePicture);
	pLayoutButtons->addWidget(_pButtonPicture);
	_pButtonCovers = new QPushButton(tr("Covers of the Songs"), this);
	_pButtonCovers->setObjectName("buttonPictureCovers");
	connect(_pButtonCovers, &QPushButton::clicked, this, [this]()
	{
		edit([this](YargCareer& rCareer) {(_selected<0 ? rCareer.picture : rCareer.tiers[size_t(_selected)].picture).clear();});
	});
	pLayoutButtons->addWidget(_pButtonCovers);
	pLayoutPicture->addLayout(pLayoutButtons);
	pLayoutPicture->addStretch(1);
	pLayoutPreview->addLayout(pLayoutPicture);
	QVBoxLayout* pLayoutDialog = new QVBoxLayout();
	pLayoutDialog->setSpacing(8);
	_pLabelDialogTitle = createLabel(tr("In YARG, about this"), this, true);
	_pLabelDialogTitle->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	pLayoutDialog->addWidget(_pLabelDialogTitle);
	_pDialog = new Dialog(this);
	_pDialog->setObjectName("gameDialog");
	QVBoxLayout* pDialogLayout = new QVBoxLayout(_pDialog);
	pDialogLayout->setContentsMargins(14, 12, 14, 12);
	QLabel* pLabelTitle = createLabel(tr("TIER UNLOCKED"), _pDialog, true);
	pLabelTitle->setStyleSheet("color: #78bef5;");
	pDialogLayout->addWidget(pLabelTitle, 0, Qt::AlignHCenter);
	_pDialogPicture = new Picture(_pSongs, 210, _pDialog);
	pDialogLayout->addWidget(_pDialogPicture, 0, Qt::AlignHCenter);
	_pLabelDialog = createLabel(QString(), _pDialog);
	_pLabelDialog->setObjectName("labelGameMessage");
	_pLabelDialog->setTextFormat(Qt::PlainText);
	_pLabelDialog->setStyleSheet("color: #f0f0f0;");
	_pLabelDialog->setAlignment(Qt::AlignCenter);
	_pLabelDialog->setWordWrap(true);
	pDialogLayout->addWidget(_pLabelDialog);
	pLayoutDialog->addWidget(_pDialog);
	pLayoutDialog->addStretch(1);
	pLayoutPreview->addLayout(pLayoutDialog, 1);
	pLayout->addLayout(pLayoutPreview);
	pLayout->addStretch(1);
}

void YargCareerGameWidget::createRows(const YargCareer& career)
{
	_rows.clear();
	delete std::exchange(_pRows, nullptr);
	_pRows = new QWidget(this);
	_pRows->setObjectName("gameRows");
	QVBoxLayout* pLayoutRows = new QVBoxLayout(_pRows);
	pLayoutRows->setContentsMargins(0, 0, 0, 6);
	static_cast<QVBoxLayout*>(layout())->insertWidget(3, _pRows);
	const auto addRow = [&](QWidget* pRow, QWidget* pName, QWidget* pMessage, QWidget* pVenue)
	{
		QHBoxLayout* pLayout = new QHBoxLayout(pRow);
		pLayout->setContentsMargins(Row::NUMBER_WIDTH, 5, 8, 5);
		pLayout->setSpacing(10);
		pName->setFixedWidth(NAME_WIDTH);
		pVenue->setFixedWidth(PLACE_WIDTH);
		pLayout->addWidget(pName);
		pLayout->addWidget(pMessage, 1);
		pLayout->addWidget(pVenue);
		pLayoutRows->addWidget(pRow);
	};
	QWidget* pHeader = new QWidget(_pRows);
	addRow(pHeader, createLabel(tr("Tier"), pHeader, false, true), createLabel(tr("Message when it opens"), pHeader, false, true), createLabel(tr("Place"), pHeader, false, true));
	for (int i=YargCareerPictures::WHOLE; i<int(career.tiers.size()); ++i)
	{
		const bool bBonus = i>=0 && career.tiers[size_t(i)].bBonus;
		Row* pRow = new Row(i, bBonus ? 0 : i+1, _pRows);
		pRow->setObjectName("rowGameTier");
		pRow->onSelected = [this, i]() {select(i);};
		pRow->pName = ElidedLabel::createTitle("labelGameTier", pRow);
		pRow->pName->setAttribute(Qt::WA_TransparentForMouseEvents);
		if (i<=0) // Always open: YARG says nothing
		{
			QLabel* pLabel = createLabel(i<0 ? tr("Its picture is behind the menu of the career") : tr("Open from the beginning"), pRow, false, true);
			pLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
			if (i<0)
			{
				addRow(pRow, pRow->pName, pLabel, new QWidget(pRow));
				_rows.push_back(pRow);
				continue;
			}
			pRow->pVenue = new QComboBox(pRow);
			addRow(pRow, pRow->pName, pLabel, pRow->pVenue);
		}
		else
		{
			pRow->pMessage = new QLineEdit(pRow);
			pRow->pMessage->setObjectName("editGameMessage");
			pRow->pMessage->setMaxLength(MAX_MESSAGE);
			pRow->pMessage->setToolTip(tr("Empty: eProDrums writes it again"));
			connect(pRow->pMessage, &QLineEdit::editingFinished, this, [this, i, pRow]()
			{
				if (pRow->pMessage->isModified())
				{
					pRow->pMessage->setModified(false);
					edit([i, text = pRow->pMessage->text().simplified()](YargCareer& rCareer) {rCareer.tiers[size_t(i)].message = text==rCareer.tiers[size_t(i)].usualMessage ? QString() : text;});
				}
			});
			pRow->pMessage->installEventFilter(this);
			pRow->pVenue = new QComboBox(pRow);
			addRow(pRow, pRow->pName, pRow->pMessage, pRow->pVenue);
		}
		pRow->pVenue->setObjectName("comboGameVenue");
		pRow->pVenue->setFocusPolicy(Qt::StrongFocus);
		pRow->pVenue->installEventFilter(this);
		for (int venue=0; venue<YargCareer::VENUE_COUNT; ++venue) {pRow->pVenue->addItem(YargCareer::getVenueName(venue));}
		connect(pRow->pVenue, &QComboBox::activated, this, [this, i](int venue) {edit([i, venue](YargCareer& rCareer) {rCareer.tiers[size_t(i)].venue = venue;});});
		_rows.push_back(pRow);
	}
	if (isVisible()) {_pRows->show();}
}

void YargCareerGameWidget::setCareer(const YargCareer& career)
{
	QStringList tierIds(career.id);
	for (const YargCareer::Tier& tier : career.tiers) {tierIds << tier.id;}
	if (career.id!=_id) {_selected = career.tiers.size()>1 ? 1 : YargCareerPictures::WHOLE;}
	if (tierIds!=_tierIds)
	{
		_tierIds = tierIds;
		_id = career.id;
		_selected = std::min(_selected, int(career.tiers.size())-1);
		createRows(career);
	}
	_pSwitches[0]->setChecked(career.bPictures);
	_pSwitches[1]->setChecked(career.bMessages);
	_pSwitches[2]->setChecked(career.bVenues);
	for (Row* pRow : _rows)
	{
		const QString name = pRow->tier<0 ? tr("The career") : career.getTierName(size_t(pRow->tier));
		static_cast<ElidedLabel*>(pRow->pName)->setName(name);
		const bool bEmpty = pRow->tier>=0 && career.tiers[size_t(pRow->tier)].songs.empty();
		if (pRow->pMessage)
		{
			pRow->pMessage->setAccessibleName(tr("Message of %1").arg(name));
			pRow->pMessage->setEnabled(career.bMessages && !bEmpty);
			pRow->pMessage->setPlaceholderText(bEmpty ? tr("No song: YARG does not have this tier") : QString());
			if (!pRow->pMessage->isModified())
			{
				pRow->pMessage->setText(_rCareers.getMessage(career, size_t(pRow->tier)));
				pRow->pMessage->setCursorPosition(0);
			}
		}
		if (pRow->pVenue)
		{
			pRow->pVenue->setAccessibleName(tr("Place of %1").arg(name));
			pRow->pVenue->setEnabled(career.bVenues && !bEmpty);
			pRow->pVenue->setCurrentIndex(career.bVenues ? career.getVenue(size_t(pRow->tier)) : int(YargCareer::USUAL_VENUE));
		}
	}
	updatePreview(career);
}

void YargCareerGameWidget::updatePreview(const YargCareer& career)
{
	for (Row* pRow : _rows)
	{
		pRow->bSelected = pRow->tier==_selected;
		pRow->update();
	}
	const QString name = _selected<0 ? career.name : career.getTierName(size_t(_selected));
	const QString& own = _selected<0 ? career.picture : career.tiers[size_t(_selected)].picture;
	if (_own.first!=own) {_own = {own, own.isEmpty() ? QImage() : YargCareerPictures::readPicture(own)};}
	const QImage& picture = _own.second;
	QStringList paths;
	for (const QString& songId : YargCareerPictures::getSongs(career, _selected))
	{
		const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(songId);
		if (pSong) {paths << pSong->path;}
	}
	static_cast<ElidedLabel*>(_pLabelPicture)->setName(tr("Picture of %1").arg(name));
	_pPicture->set(paths, name, picture);
	const bool bShown = _selected!=0; // The first tier is always open: YARG shows nothing
	_pPicture->setVisible(career.bPictures && bShown);
	_pLabelPicture->setVisible(bShown);
	_pButtonPicture->setVisible(bShown);
	_pButtonCovers->setVisible(bShown);
	_pButtonCovers->setEnabled(!own.isEmpty());
	_pDialogPicture->set(paths, name, picture);
	_pDialogPicture->setVisible(career.bPictures);
	const bool bDialog = _selected>0;
	_pDialog->setVisible(bDialog);
	_pLabelDialogTitle->setVisible(bDialog);
	_pLabelDialog->setText(bDialog ? (career.bMessages ? _rCareers.getMessage(career, size_t(_selected)) : tr("The usual message of YARG")) : QString());
}

void YargCareerGameWidget::edit(const std::function<void(YargCareer&)>& change)
{
	const YargCareer* pCareer = _rCareers.find(_id);
	if (pCareer)
	{
		YargCareer career = *pCareer;
		change(career);
		_rCareers.set(career);
	}
}

void YargCareerGameWidget::select(int tier)
{
	const YargCareer* pCareer = _rCareers.find(_id);
	if (pCareer && tier!=_selected)
	{
		_selected = tier;
		updatePreview(*pCareer);
	}
}

void YargCareerGameWidget::choosePicture()
{
	const QString path = QFileDialog::getOpenFileName(this, tr("Choose a Picture"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation), tr("Pictures (*.png *.jpg *.jpeg *.webp *.bmp)"));
	if (path.isEmpty())
	{
		return;
	}
	if (YargCareerPictures::readPicture(path).isNull())
	{
		QMessageBox::warning(this, tr("Choose a Picture"), tr("This picture can't be read."));
		return;
	}
	edit([this, &path](YargCareer& rCareer) {(_selected<0 ? rCareer.picture : rCareer.tiers[size_t(_selected)].picture) = path;});
}

bool YargCareerGameWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	if (pEvent->type()==QEvent::FocusIn && pWidget)
	{
		select(static_cast<Row*>(pWidget->parentWidget())->tier); // Its preview
	}
	return QWidget::eventFilter(pObject, pEvent);
}
