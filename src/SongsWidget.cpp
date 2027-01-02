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

#include "SongsWidget.h"
#include "EProPlot.h"
#include "GroupFrame.h"
#include "Icons.h"
#include "MusicKey.h"
#include "Rehearsal.h"
#include "SongCards.h"
#include "SongTags.h"
#include "Songs.h"
#include "SoundMixer.h"
#include "Theme.h"
#include "WrapLayout.h"
#include "YargCareersWidget.h"

#include <QtCore/QEvent>
#include <QtCore/QLocale>
#include <QtGui/QAction>
#include <QtGui/QHelpEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QApplication>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStackedLayout>
#include <QtWidgets/QStyledItemDelegate>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QWidgetAction>

#include <algorithm>
#include <cmath>
#include <set>

namespace
{
	const QColor COLOR_WEAK(255, 150, 45);
	const QColor COLOR_GOOD(85, 205, 120);
	const int DOT_COUNT = 6;
	const int DOT_SIZE = 7;
	const int NEXT_COVER_SIZE = 96;
	const int NOTE_WIDTH = 220;
	const int MAX_SUGGESTIONS = 12;
	const int MAX_RESULTS = 5;

	enum Role
	{
		ROLE_ID = Qt::UserRole,
		ROLE_SORT,
		ROLE_ARTIST,
		ROLE_NOTE		///< "3 notes from the full combo"
	};

	enum SetlistColumn
	{
		SETLIST_NUMBER,
		SETLIST_SONG,
		SETLIST_CONTAINS,	///< Only if the songs were chosen for a technique
		SETLIST_KEY,		///< Only if the setlist has a setting for the rehearsals
		SETLIST_SPEED,
		SETLIST_NOTE,
		SETLIST_LENGTH,
		SETLIST_RESULT
	};

	QString getPercentText(double percent) {return SongsWidget::tr("%1 %").arg(QLocale().toString(std::floor(10*percent+0.001)/10, 'f', percent>=100 ? 0 : 1));}

	QString getLengthText(double length)
	{
		const int seconds = qRound(length);
		return QString("%1:%2").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0'));
	}

	QString getDotsText(int drums) {return QString(std::min(drums, DOT_COUNT), QChar(0x25CF))+QString(std::max(0, DOT_COUNT-drums), QChar(0x25CB));}

	/// The numbers are not sorted like texts
	class Item : public QTreeWidgetItem
	{
	public:
		using QTreeWidgetItem::QTreeWidgetItem;

		bool operator<(const QTreeWidgetItem& other) const override
		{
			const int column = treeWidget() ? treeWidget()->sortColumn() : 0;
			const QVariant a = data(column, ROLE_SORT);
			const QVariant b = other.data(column, ROLE_SORT);
			return a.typeId()==QMetaType::QString ? QString::localeAwareCompare(a.toString(), b.toString())<0 : a.toDouble()<b.toDouble();
		}
	};

	/// Cover and two lines for the song, and the dots of the difficulty
	class SongDelegate : public QStyledItemDelegate
	{
	public:
		/// @param drumsColumn -1 if there is none
		SongDelegate(Songs* pSongs, int songColumn, int drumsColumn, QObject* pParent):QStyledItemDelegate(pParent),
			_pSongs(pSongs),
			_songColumn(songColumn),
			_drumsColumn(drumsColumn)
		{
		}

		QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
		{
			QSize size = QStyledItemDelegate::sizeHint(option, index);
			size.setHeight(2*option.fontMetrics.height()+10);
			if (index.column()==_drumsColumn)
			{
				size.setWidth(DOT_COUNT*(DOT_SIZE+3)+12);
			}
			return size;
		}

		void paint(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
		{
			if (index.column()!=_songColumn && index.column()!=_drumsColumn)
			{
				QStyledItemDelegate::paint(pPainter, option, index);
				return;
			}
			QStyleOptionViewItem background = option;
			initStyleOption(&background, index);
			background.text.clear();
			const QWidget* pWidget = option.widget;
			(pWidget ? pWidget->style() : QApplication::style())->drawControl(QStyle::CE_ItemViewItem, &background, pPainter, pWidget);

			const bool bSelected = option.state & QStyle::State_Selected;
			const bool bLightSelection = Theme::getStyleName().startsWith("windows", Qt::CaseInsensitive); // The rows stay clear in the styles of Windows
			const QColor color = option.palette.color(bSelected && !bLightSelection ? QPalette::HighlightedText : QPalette::Text);
			QColor lightColor = color;
			lightColor.setAlphaF(0.65f);
			pPainter->save();
			if (index.column()==_drumsColumn)
			{
				const int drums = index.data(ROLE_SORT).toInt();
				pPainter->setRenderHint(QPainter::Antialiasing);
				pPainter->setPen(Qt::NoPen);
				for (int i=0; i<DOT_COUNT && drums>=0; ++i)
				{
					QColor dotColor = color;
					dotColor.setAlphaF(i<drums ? 1.f : 0.2f);
					pPainter->setBrush(dotColor);
					pPainter->drawEllipse(QRectF(option.rect.left()+6+i*(DOT_SIZE+3), option.rect.center().y()-DOT_SIZE/2., DOT_SIZE, DOT_SIZE));
				}
				pPainter->restore();
				return;
			}
			const int coverSize = option.rect.height()-6;
			const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(index.data(ROLE_ID).toString());
			_pSongs->getCovers().draw(*pPainter, QRect(option.rect.left()+4, option.rect.top()+3, coverSize, coverSize), pSong ? pSong->path : QString(), color);
			const QFont font = getTitleFont(option, index);
			const SongTags::Layout tags = getTags(option, index);
			tags.draw(*pPainter);
			const QRect area = getTextArea(option.rect).adjusted(0, 0, -tags.getWidth(), 0);
			pPainter->setFont(font);
			pPainter->setPen(color);
			const QRect top(area.left(), area.top(), area.width(), area.height()/2);
			const QRect bottom(area.left(), top.bottom()+1, area.width(), area.height()/2);
			const QRect eliteRect = getEliteRect(option, index);
			pPainter->drawText(top, Qt::AlignLeft|Qt::AlignVCenter, QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight, top.width()-(eliteRect.isValid() ? SongTags::getEliteWidth(option.font) : 0)));
			if (eliteRect.isValid())
			{
				SongTags::drawElite(*pPainter, eliteRect, option.font, color);
			}
			pPainter->setFont(option.font);
			const QString note = index.data(ROLE_NOTE).toString();
			const int noteWidth = getNoteWidth(option, index);
			const QString artist = option.fontMetrics.elidedText(index.data(ROLE_ARTIST).toString(), Qt::ElideRight, std::max(40, bottom.width()-noteWidth));
			pPainter->setPen(lightColor);
			pPainter->drawText(bottom, Qt::AlignLeft|Qt::AlignVCenter, artist);
			if (!note.isEmpty())
			{
				pPainter->setPen(bSelected ? color : COLOR_GOOD);
				const QRect noteRect = bottom.adjusted(option.fontMetrics.horizontalAdvance(artist)+10, 0, 0, 0);
				pPainter->drawText(noteRect, Qt::AlignLeft|Qt::AlignVCenter, option.fontMetrics.elidedText(note, Qt::ElideRight, noteRect.width()));
			}
			pPainter->restore();
		}

		bool helpEvent(QHelpEvent* pEvent, QAbstractItemView* pView, const QStyleOptionViewItem& option, const QModelIndex& index) override
		{
			const QRect eliteRect = index.column()==_songColumn ? getEliteRect(option, index) : QRect();
			if (eliteRect.isValid() && eliteRect.adjusted(-2, -3, 2, 3).contains(pEvent->pos()))
			{
				QToolTip::showText(pEvent->globalPos(), SongTags::getEliteToolTip(), pView->viewport(), eliteRect);
				return true;
			}
			const int technique = index.column()==_songColumn ? getTags(option, index).find(pEvent->pos()) : -1;
			const SongHistory::Song* pSong = technique>=0 ? _pSongs->getHistory().getData().find(index.data(ROLE_ID).toString()) : nullptr;
			if (!pSong)
			{
				return QStyledItemDelegate::helpEvent(pEvent, pView, option, index);
			}
			QToolTip::showText(pEvent->globalPos(), SongTags::getToolTip(pSong->techniques, technique, _pSongs->isTechniqueActive(technique)), pView->viewport(), getTags(option, index).getRect(technique));
			return true;
		}

		/// Icons of a song
		SongTags::Layout getTags(const QStyleOptionViewItem& option, const QModelIndex& index) const
		{
			const int artistWidth = option.fontMetrics.horizontalAdvance(index.data(ROLE_ARTIST).toString())+getNoteWidth(option, index);
			const int titleWidth = QFontMetrics(getTitleFont(option, index)).horizontalAdvance(index.data().toString())+(isElite(index) ? SongTags::getEliteWidth(option.font) : 0);
			return SongTags::Layout(_pSongs->getTags(index.data(ROLE_ID).toString()), getTextArea(option.rect), std::max(titleWidth, artistWidth));
		}

		/// Mark after the title of a song which has a track for the Elite Drums. @return Empty without this track
		QRect getEliteRect(const QStyleOptionViewItem& option, const QModelIndex& index) const
		{
			if (!isElite(index))
			{
				return QRect();
			}
			const QRect area = getTextArea(option.rect).adjusted(0, 0, -getTags(option, index).getWidth(), 0);
			const QRect top(area.left(), area.top(), area.width(), area.height()/2);
			const QFontMetrics metrics(getTitleFont(option, index));
			const QString title = metrics.elidedText(index.data().toString(), Qt::ElideRight, top.width()-SongTags::getEliteWidth(option.font));
			return SongTags::getEliteRect(top, metrics.horizontalAdvance(title), option.font);
		}

	private:
		static QRect getTextArea(const QRect& rect) {return rect.adjusted(rect.height()-6+12, 4, -4, -4);}

		bool isElite(const QModelIndex& index) const
		{
			const SongHistory::Song* pSong = _pSongs->getHistory().getData().find(index.data(ROLE_ID).toString());
			return pSong && pSong->eliteNotes>0;
		}

		QFont getTitleFont(const QStyleOptionViewItem& option, const QModelIndex& index) const
		{
			const QVariant value = index.data(Qt::FontRole);
			QFont font = value.isValid() ? value.value<QFont>().resolve(option.font) : option.font;
			font.setBold(_drumsColumn>=0 || font.bold()); // In a setlist, only the next song
			return font;
		}

		static int getNoteWidth(const QStyleOptionViewItem& option, const QModelIndex& index)
		{
			const QString note = index.data(ROLE_NOTE).toString();
			return note.isEmpty() ? 0 : option.fontMetrics.horizontalAdvance(note)+10;
		}

	private:
		Songs*	_pSongs;
		int		_songColumn;
		int		_drumsColumn;
	};

	QTreeWidget* createTree(const QString& name, const QStringList& headers, QWidget* pParent)
	{
		QTreeWidget* pTree = new QTreeWidget(pParent);
		pTree->setObjectName(name);
		pTree->setHeaderLabels(headers);
		pTree->setRootIsDecorated(false);
		pTree->setUniformRowHeights(true);
		pTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
		pTree->setAllColumnsShowFocus(true);
		pTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
		pTree->header()->setStretchLastSection(false);
		pTree->header()->setSectionsMovable(false);
		pTree->viewport()->setMouseTracking(true);
		return pTree;
	}
}

SongGroupsView::SongGroupsView(const QString& title, QWidget* pParent):QWidget(pParent),
	_title(title)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SongGroupsView::setGroups(const std::vector<SongAnalysis::Group>& groups)
{
	_groups = groups;
	_groups.resize(std::min(_groups.size(), size_t(MAX_COUNT)));
	setVisible(!_groups.empty());
	updateGeometry();
	update();
}

QSize SongGroupsView::sizeHint() const {return QSize(260, (int(_groups.size())+1)*(fontMetrics().height()+5)+14);}
QSize SongGroupsView::minimumSizeHint() const {return QSize(180, sizeHint().height());}

void SongGroupsView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(palette().alternateBase());
	painter.drawRoundedRect(rect(), 5, 5);
	const int step = fontMetrics().height()+5;
	const QRect area = rect().adjusted(10, 6, -10, -6);
	const QColor color = palette().color(QPalette::WindowText);
	QFont bold = font();
	bold.setBold(true);
	painter.setFont(bold);
	painter.setPen(color);
	painter.drawText(QRect(area.left(), area.top(), area.width(), step), Qt::AlignLeft|Qt::AlignVCenter, _title);
	painter.setFont(font());
	const int nameWidth = area.width()*36/100;
	const int percentWidth = fontMetrics().horizontalAdvance(" 100 %")+4;
	for (size_t i=0; i<_groups.size(); ++i)
	{
		const SongAnalysis::Group& group = _groups[i];
		const QRect line(area.left(), area.top()+step*int(i+1), area.width(), step);
		painter.setPen(color);
		painter.drawText(line, Qt::AlignLeft|Qt::AlignVCenter, fontMetrics().elidedText(QString("%1 (%2)").arg(group.name).arg(group.songCount), Qt::ElideRight, nameWidth-6));
		painter.drawText(line, Qt::AlignRight|Qt::AlignVCenter, tr("%1 %").arg(qRound(group.percent)));
		QRectF bar(line.left()+nameWidth, line.center().y()-2.5, std::max(10, line.width()-nameWidth-percentWidth), 6);
		QColor background = color;
		background.setAlphaF(0.15f);
		painter.setPen(Qt::NoPen);
		painter.setBrush(background);
		painter.drawRoundedRect(bar, 3, 3);
		bar.setWidth(bar.width()*std::max(0., std::min(100., group.percent))/100);
		painter.setBrush(group.bWeak ? COLOR_WEAK : palette().color(QPalette::Highlight));
		painter.drawRoundedRect(bar, 3, 3);
	}
}

SongsWidget::SongsWidget(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_bUpdating(false),
	_listRevision(-1),
	_bSetlistDirty(false),
	_bTagPressed(false),
	_pTabs(new QTabWidget(this))
{
	setObjectName("songsWidget");
	_pTabs->setObjectName("tabSongs");
	_pTabs->setDocumentMode(true);
	_pTabs->addTab(createSongsPage(), tr("Songs"));
	_pTabs->addTab(createSetlistsPage(), tr("Setlists"));
	_pCareers = new YargCareersWidget(_pSongs, this);
	_pTabs->addTab(_pCareers, Icons::get(Icons::GAME), tr("YARG Careers"));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(4, 4, 4, 0);
	pLayout->addWidget(_pTabs);
	const auto update = [this]()
	{
		if (_listRevision!=_pSongs->getHistory().getRevision()) // Not for the setlists
		{
			updateSongs();
		}
		updateSetlists();
	};
	connect(_pTabs, &QTabWidget::currentChanged, this, [this]()
	{
		if (_bSetlistDirty && _pTreeSetlist->isVisible())
		{
			updateSetlists();
		}
	});
	connect(_pSongs, &Songs::signalChanged, this, update);
	connect(_pSongs, &Songs::signalListChanged, this, &SongsWidget::updateSongs);
	connect(&_pSongs->getCovers(), &SongCovers::signalLoaded, this, [this]()
	{
		_pTree->viewport()->update();
		_pTreeSetlist->viewport()->update();
		updateNextCover();
	});
	connect(_pSongs, &Songs::signalProgress, this, [this](const QString& text)
	{
		_pLabelMessage->setText(text);
		_pLabelMessage->setVisible(!text.isEmpty());
	});
	update();
}

QWidget* SongsWidget::createSongsPage()
{
	QWidget* pPage = new QWidget(this);
	QVBoxLayout* pLayout = new QVBoxLayout(pPage);
	pLayout->setContentsMargins(0, 6, 0, 4);
	QHBoxLayout* pLayoutKind = new QHBoxLayout();
	QHBoxLayout* pLayoutButtonsKind = new QHBoxLayout();
	pLayoutButtonsKind->setSpacing(0);
	_pButtonsKind = new QButtonGroup(this);
	const auto addKind = [&](SongAnalysis::Kind kind, const char* szName, const QString& text, const QString& toolTip)
	{
		QPushButton* pButton = new QPushButton(text, pPage);
		pButton->setObjectName(szName);
		pButton->setToolTip(toolTip);
		pButton->setCheckable(true);
		_pButtonsKind->addButton(pButton, kind);
		pLayoutButtonsKind->addWidget(pButton);
	};
	addKind(SongAnalysis::ALL, "buttonSongsAll", tr("All my songs"), tr("All the songs of the folders of YARG"));
	addKind(SongAnalysis::PLAYED, "buttonSongsPlayed", tr("Played"), tr("The songs that you have already played with the drums"));
	addKind(SongAnalysis::NOT_PLAYED, "buttonSongsNotPlayed", tr("Not played"), tr("The songs that you have never played with the drums"));
	connect(_pButtonsKind, &QButtonGroup::idClicked, this, [this]() {onFilterChanged();});
	pLayoutKind->addLayout(pLayoutButtonsKind);
	QHBoxLayout* pLayoutFilter = new QHBoxLayout();
	_pEditSearch = new QLineEdit(pPage);
	_pEditSearch->setObjectName("editSongSearch");
	_pEditSearch->setPlaceholderText(tr("Search..."));
	_pEditSearch->setClearButtonEnabled(true);
	_pEditSearch->setMinimumWidth(110);
	_pEditSearch->setMaximumWidth(320);
	connect(_pEditSearch, &QLineEdit::textChanged, this, [this]() {onFilterChanged();});
	pLayoutKind->addWidget(_pEditSearch, 1);
	const auto createCombo = [&](const char* szName, const QStringList& texts, const QString& toolTip)
	{
		QComboBox* pCombo = new QComboBox(pPage);
		pCombo->setObjectName(szName);
		pCombo->addItems(texts);
		pCombo->setToolTip(toolTip);
		pCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		pCombo->setMinimumContentsLength(8);
		pCombo->setFocusPolicy(Qt::StrongFocus); // The mouse wheel only changes the clicked one
		pCombo->installEventFilter(this);
		connect(pCombo, &QComboBox::currentIndexChanged, this, [this]() {onFilterChanged();});
		pLayoutFilter->addWidget(pCombo);
		return pCombo;
	};
	_pComboStyle = createCombo("comboSongStyle", {tr("All styles")}, tr("Style of the songs"));
	QStringList drums(tr("Any difficulty"));
	for (int i=0; i<=DOT_COUNT; ++i)
	{
		drums << getDotsText(i);
	}
	drums << tr("No drums");
	_pComboDrums = createCombo("comboSongDrums", drums, tr("Difficulty of the drums, written in the song. The songs without any drum note are hidden: No drums displays them"));
	QStringList tempos(tr("Any tempo"));
	for (int i=0; i<SongAnalysis::TEMPO_COUNT; ++i)
	{
		tempos << SongAnalysis::getTempoName(i);
	}
	_pComboTempo = createCombo("comboSongTempo", tempos, tr("Beats per minute"));
	QStringList lengths(tr("Any length"));
	for (int i=0; i<SongAnalysis::LENGTH_COUNT; ++i)
	{
		lengths << SongAnalysis::getLengthName(i);
	}
	_pComboLength = createCombo("comboSongLength", lengths, tr("Length of the songs"));
	_pButtonContains = new QPushButton(pPage);
	_pButtonContains->setObjectName("buttonSongContains");
	_pButtonContains->setToolTip(tr("Fills, rolls, double pedal, triplets... that the songs must have or not"));
	QMenu* pMenuContains = new QMenu(_pButtonContains);
	QWidgetAction* pActionContains = new QWidgetAction(pMenuContains);
	pActionContains->setDefaultWidget(createContains(pMenuContains));
	pMenuContains->addAction(pActionContains);
	_pButtonContains->setMenu(pMenuContains);
	pLayoutFilter->addWidget(_pButtonContains);
	_pComboDays = createCombo("comboSongDays", {}, tr("When the songs were played"));
	{
		const QSignalBlocker blocker(_pComboDays);
		for (const auto& period : std::initializer_list<std::pair<QString, int>>({{tr("All the time"), 0}, {tr("Last month"), 31}, {tr("Last 3 months"), 92}, {tr("Last year"), 366}}))
		{
			_pComboDays->addItem(period.first, period.second);
		}
	}
	_pComboKit = createCombo("comboSongKit", {tr("All drum kits")}, tr("Drum kit of eProDrums when the song was played. It is not known for the songs played without eProDrums"));
	_pLabelCount = new QLabel(pPage);
	_pLabelCount->setObjectName("labelSongCount");
	pLayoutKind->addStretch(1);
	pLayoutKind->addWidget(_pLabelCount);
	pLayoutFilter->addStretch(1);
	pLayout->addLayout(pLayoutKind);
	pLayout->addLayout(pLayoutFilter);

	_pTree = createTree("treeSongs", {tr("Song"), tr("Best"), tr("Your level"), tr("Drums"), tr("bpm"), tr("Style"), tr("Plays"), tr("Last"), tr("Weak point"), tr("Contains")}, pPage);
	_pTree->setItemDelegate(new SongDelegate(_pSongs, COLUMN_SONG, COLUMN_DRUMS, _pTree));
	_pTree->viewport()->installEventFilter(this);
	_pTree->header()->setMinimumSectionSize(36);
	_pTree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	_pTree->header()->setSectionResizeMode(COLUMN_SONG, QHeaderView::Stretch);
	const std::map<int, QString> toolTips = {{COLUMN_BEST, tr("Best percentage, with the hardest difficulty that you have played. In blue: the probable one in Expert, for a song that you have never played")},
		{COLUMN_LEVEL, tr("Compared with your other songs of the same drums difficulty. Negative: you usually play better than this")}, {COLUMN_DRUMS, tr("Difficulty of the drums, written in the song")}, {COLUMN_CONTAINS, tr("How many times in the song. Click to sort the songs by the number per minute of the first one")},
		{COLUMN_WEAK, tr("Pattern that you miss the most in this song, compared with the other notes at the same speed. In orange: a pattern that you miss in your other songs")}};
	for (const auto& toolTip : toolTips)
	{
		_pTree->headerItem()->setToolTip(toolTip.first, toolTip.second);
	}
	for (int column : {COLUMN_BEST, COLUMN_LEVEL, COLUMN_TEMPO, COLUMN_PLAYS})
	{
		_pTree->headerItem()->setTextAlignment(column, Qt::AlignRight|Qt::AlignVCenter);
	}
	_pTree->setSortingEnabled(true);
	_pTree->sortByColumn(COLUMN_LAST, Qt::DescendingOrder);
	connect(_pTree, &QTreeWidget::itemSelectionChanged, this, [this]() {onSelectionChanged();});
	_pTree->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(_pTree, &QWidget::customContextMenuRequested, this, [this](const QPoint& position)
	{
		if (!getSelectedIds().isEmpty())
		{
			QMenu menu;
			if (getSelectedIds().size()==1)
			{
				fillSongMenu(&menu, getSelectedIds()[0]);
			}
			else
			{
				fillSetlistMenu(&menu, getSelectedIds());
			}
			menu.exec(_pTree->viewport()->mapToGlobal(position));
		}
	});
	pLayout->addWidget(_pTree, 1);

	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	_pButtonAdd = new QPushButton(Icons::get(Icons::ADD), tr("Add to a Setlist"), pPage);
	_pButtonAdd->setObjectName("buttonAddToSetlist");
	QMenu* pMenu = new QMenu(_pButtonAdd);
	connect(pMenu, &QMenu::aboutToShow, this, [this, pMenu]() {fillSetlistMenu(pMenu, getSelectedIds());});
	_pButtonAdd->setMenu(pMenu);
	pLayoutButtons->addWidget(_pButtonAdd);
	_pButtonSimilar = new QPushButton(tr("Songs like this one"), pPage);
	_pButtonSimilar->setObjectName("buttonSimilarSongs");
	_pButtonSimilar->setToolTip(tr("The songs with the closest drum rhythms, at the same speed"));
	_pButtonSimilar->setCheckable(true);
	connect(_pButtonSimilar, &QPushButton::clicked, this, [this]() {updateSuggestions();});
	pLayoutButtons->addWidget(_pButtonSimilar);
	_pLabelMessage = new QLabel(pPage);
	_pLabelMessage->setObjectName("labelSongsMessage");
	_pLabelMessage->hide();
	pLayoutButtons->addWidget(_pLabelMessage, 1);
	pLayoutButtons->addStretch(1);
	pLayout->addLayout(pLayoutButtons);

	_pSuggestions = new SongCards(_pSongs, 3, pPage);
	_pSuggestions->setObjectName("songSuggestions");
	connect(_pSuggestions, &SongCards::signalClicked, this, &SongsWidget::showSong);
	connect(_pSuggestions, &SongCards::signalTechnique, this, &SongsWidget::onTechniqueClicked);
	connect(_pSuggestions, &SongCards::signalAdd, this, [this](const QString& songId, QPushButton* pButton)
	{
		QMenu menu;
		fillSetlistMenu(&menu, QStringList(songId));
		menu.exec(pButton->mapToGlobal(QPoint(0, pButton->height())));
	});
	pLayout->addWidget(_pSuggestions);

	QHBoxLayout* pLayoutGroups = new QHBoxLayout();
	_pStyles = new SongGroupsView(tr("By style"), pPage);
	_pStyles->setObjectName("songStyles");
	_pTempos = new SongGroupsView(tr("By tempo"), pPage);
	_pTempos->setObjectName("songTempos");
	pLayoutGroups->addWidget(_pStyles, 1, Qt::AlignTop);
	pLayoutGroups->addWidget(_pTempos, 1, Qt::AlignTop);
	pLayout->addLayout(pLayoutGroups);
	return pPage;
}

/// The hands on the left, the feet and the rhythm on the right
QWidget* SongsWidget::createContains(QWidget* pParent)
{
	QWidget* pContent = new QWidget(pParent);
	pContent->setObjectName("songContains");
	QHBoxLayout* pLayout = new QHBoxLayout(pContent);
	pLayout->setSpacing(24);
	QGridLayout* pColumns[2];
	for (QGridLayout*& rpColumn : pColumns)
	{
		rpColumn = new QGridLayout();
		rpColumn->setVerticalSpacing(4);
		rpColumn->setHorizontalSpacing(0);
		rpColumn->setColumnMinimumWidth(1, 12);
		pLayout->addLayout(rpColumn);
	}
	const QStringList TEXTS = {tr("Any"), tr("With"), tr("A lot"), tr("Without")};
	const QStringList TOOL_TIPS = {QString(), QString(), tr("More often than in three quarters of the songs which have it"), QString()};
	int group = -1;
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		QGridLayout* pColumn = pColumns[SongTechniques::getGroup(i)==SongTechniques::HANDS ? 0 : 1];
		if (SongTechniques::getGroup(i)!=group)
		{
			group = SongTechniques::getGroup(i);
			QLabel* pTitle = new QLabel(SongTechniques::getGroupName(group), pContent);
			QFont font = pTitle->font();
			font.setBold(true);
			pTitle->setFont(font);
			pColumn->addWidget(pTitle, pColumn->rowCount(), 0, 1, -1);
		}
		const int row = pColumn->rowCount();
		QLabel* pLabel = new QLabel(SongTechniques::getName(i), pContent);
		pLabel->setToolTip(SongTechniques::getToolTip(i));
		QHBoxLayout* pLayoutName = new QHBoxLayout();
		pLayoutName->setSpacing(8);
		pLayoutName->addWidget(new SongTagIcon(i, pContent));
		pLayoutName->addWidget(pLabel, 1);
		pColumn->addLayout(pLayoutName, row, 0);
		QButtonGroup* pGroup = new QButtonGroup(this);
		for (int contains=0; contains<SongAnalysis::CONTAINS_COUNT; ++contains)
		{
			QPushButton* pButton = new QPushButton(TEXTS[contains], pContent);
			pButton->setObjectName(QString("contains_%1_%2").arg(SongTechniques::getKey(i)).arg(contains));
			pButton->setToolTip(TOOL_TIPS[contains]);
			pButton->setCheckable(true);
			pButton->setChecked(contains==SongAnalysis::ANY);
			pGroup->addButton(pButton, contains);
			pColumn->addWidget(pButton, row, 2+contains);
		}
		connect(pGroup, &QButtonGroup::idClicked, this, [this]() {onFilterChanged();});
		_contains.push_back(pGroup);
	}

	// The track of the song: no icon, and a song has it or not
	const int eliteRow = pColumns[1]->rowCount();
	QLabel* pLabelElite = new QLabel(tr("Track for the Elite Drums"), pContent);
	pLabelElite->setToolTip(tr("The songs written for the drums of a real kit: open hi-hat, flams, ghost notes, two crashes. Their scores are written with this track"));
	QHBoxLayout* pLayoutElite = new QHBoxLayout();
	pLayoutElite->setContentsMargins(SongTags::ICON_SIZE+8, 0, 0, 0); // Under the names of the techniques
	pLayoutElite->addWidget(pLabelElite, 1);
	pColumns[1]->addLayout(pLayoutElite, eliteRow, 0);
	_pElite = new QButtonGroup(this);
	for (int contains : {SongAnalysis::ANY, SongAnalysis::WITH, SongAnalysis::WITHOUT})
	{
		QPushButton* pButton = new QPushButton(TEXTS[contains], pContent);
		pButton->setObjectName(QString("contains_elite_%1").arg(contains));
		pButton->setCheckable(true);
		pButton->setChecked(contains==SongAnalysis::ANY);
		_pElite->addButton(pButton, contains);
		pColumns[1]->addWidget(pButton, eliteRow, 2+contains);
	}
	connect(_pElite, &QButtonGroup::idClicked, this, [this]() {onFilterChanged();});
	QPushButton* pButtonClear = new QPushButton(tr("Clear"), pContent);
	pButtonClear->setObjectName("buttonClearContains");
	connect(pButtonClear, &QPushButton::clicked, this, [this]()
	{
		for (QButtonGroup* pGroup : _contains)
		{
			pGroup->button(SongAnalysis::ANY)->setChecked(true);
		}
		_pElite->button(SongAnalysis::ANY)->setChecked(true);
		onFilterChanged();
	});
	pColumns[1]->addWidget(pButtonClear, pColumns[1]->rowCount(), 2, 1, -1, Qt::AlignRight);
	for (QGridLayout* pColumn : pColumns)
	{
		pColumn->setRowStretch(pColumn->rowCount(), 1);
	}
	return pContent;
}

QWidget* SongsWidget::createSetlistsPage()
{
	QWidget* pPage = new QWidget(this);
	QVBoxLayout* pLayout = new QVBoxLayout(pPage);
	pLayout->setContentsMargins(0, 6, 0, 4);
	// What acts on the setlist, then its songs
	QVBoxLayout* pLayoutSetlist = GroupFrame::add(pLayout, "frameSetlist");
	QVBoxLayout* pLayoutSongs = GroupFrame::add(pLayout, "frameSetlistSongs", QString(), 1);
	QHBoxLayout* pLayoutTop = new QHBoxLayout();
	const auto createButton = [&](const char* szName, const QString& text, const QString& toolTip, QBoxLayout* pLayoutButtons)
	{
		QPushButton* pButton = new QPushButton(text, pPage);
		pButton->setObjectName(szName);
		pButton->setToolTip(toolTip);
		pLayoutButtons->addWidget(pButton);
		return pButton;
	};
	_pComboSetlist = new QComboBox(pPage);
	_pComboSetlist->setObjectName("comboSetlist");
	_pComboSetlist->setFocusPolicy(Qt::StrongFocus);
	_pComboSetlist->installEventFilter(this);
	_pComboSetlist->setMinimumContentsLength(22);
	connect(_pComboSetlist, &QComboBox::currentIndexChanged, this, [this]()
	{
		if (!_bUpdating)
		{
			updateSetlists();
		}
	});
	pLayoutTop->addWidget(_pComboSetlist);
	QPushButton* pButtonPropose = createButton("buttonProposeSetlist", tr("New Setlist"), tr("Empty, or with songs chosen for you"), pLayoutTop);
	pButtonPropose->setIcon(Icons::get(Icons::ADD));
	QMenu* pMenu = new QMenu(pButtonPropose);
	pMenu->addAction(tr("Empty..."), this, [this]()
	{
		bool bOk = false;
		const QString name = QInputDialog::getText(this, tr("New Setlist"), tr("Name of the setlist:"), QLineEdit::Normal, tr("My setlist"), &bOk);
		if (bOk)
		{
			showSetlist(_pSongs->createSetlist(name, {}));
		}
	});
	pMenu->addSeparator();
	for (int proposal : {SongAnalysis::NEW_SONGS, SongAnalysis::TO_WORK_ON, SongAnalysis::NEAR_FULL_COMBO, SongAnalysis::FORGOTTEN})
	{
		pMenu->addAction(SongAnalysis::getProposalName(proposal), this, [this, proposal]() {propose(proposal, 30);});
	}
	for (int minutes : {20, 40})
	{
		pMenu->addAction(tr("A session of %1 minutes: easy songs, then songs to work on and new ones").arg(minutes), this, [this, minutes]() {propose(SongAnalysis::SESSION, minutes);});
	}
	pMenu->addSeparator();
	QMenu* pMenuTechnique = pMenu->addMenu(tr("By technique"));
	pMenuTechnique->setObjectName("menuTechniques");
	for (int i=0; i<SongTechniques::COUNT; ++i)
	{
		if (i==0 || SongTechniques::getGroup(i)!=SongTechniques::getGroup(i-1))
		{
			pMenuTechnique->addSection(SongTechniques::getGroupName(SongTechniques::getGroup(i)));
		}
		pMenuTechnique->addAction(SongTags::getIcon(i), SongTechniques::getName(i), this, [this, i]() {propose(SongAnalysis::TECHNIQUE, 30, i);})->setToolTip(SongTechniques::getToolTip(i));
	}
	pMenuTechnique->setToolTipsVisible(true);
	pButtonPropose->setMenu(pMenu);
	pLayoutTop->addStretch(1);
	_pButtonRename = createButton("buttonRenameSetlist", tr("Rename..."), QString(), pLayoutTop);
	connect(_pButtonRename, &QPushButton::clicked, this, [this]()
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
		bool bOk = false;
		const QString id = getSetlist(); // Another one can be displayed meanwhile
		const QString name = pSetlist ? QInputDialog::getText(this, tr("Rename"), tr("Name of the setlist:"), QLineEdit::Normal, pSetlist->name, &bOk) : QString();
		if (bOk)
		{
			_pSongs->renameSetlist(id, name);
		}
	});
	_pButtonDelete = createButton("buttonDeleteSetlist", tr("Delete"), QString(), pLayoutTop);
	connect(_pButtonDelete, &QPushButton::clicked, this, [this]()
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
		if (!pSetlist)
		{
			return;
		}
		const QString id = pSetlist->id;
		const QString text = pSetlist->edition.isEmpty() ? tr("Delete the setlist \"%1\"?") : tr("Delete the setlist \"%1\", and its playlist in YARG?");
		if (QMessageBox::question(this, tr("Delete"), text.arg(pSetlist->name))==QMessageBox::Yes)
		{
			const QString& error = _pSongs->removeSetlist(id);
			if (!error.isEmpty())
			{
				QMessageBox::warning(this, tr("Delete"), error);
			}
		}
	});
	pLayoutSetlist->addLayout(pLayoutTop);
	QHBoxLayout* pLayoutPlay = new QHBoxLayout();
	_pButtonRehearse = createButton("buttonRehearse", tr("Rehearse"), tr("With your band: the songs one after the other on the full screen, the score scrolls and nothing is checked"), pLayoutPlay);
	_pButtonRehearse->setIcon(Icons::get(Icons::BAND));
	connect(_pButtonRehearse, &QPushButton::clicked, this, [this]() {emit signalRehearse(getSetlist(), 0);});
	_pButtonStart = createButton("buttonStartSetlist", QString(), tr("eProDrums displays the next song, and ticks each song that you play in YARG. Choose the songs in YARG as usual"), pLayoutPlay);
	connect(_pButtonStart, &QPushButton::clicked, this, [this]()
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
		if (pSetlist)
		{
			const QString id = pSetlist->id;
			pSetlist->bStarted ? _pSongs->stopSetlist(id) : _pSongs->startSetlist(id);
		}
	});
	_pButtonSend = createButton("buttonSendSetlist", tr("Send to YARG"), tr("The setlist becomes a playlist of YARG, at its next start. Your favorites and your other playlists do not change"), pLayoutPlay);
	_pButtonSend->setIcon(Icons::get(Icons::GAME));
	connect(_pButtonSend, &QPushButton::clicked, this, [this]()
	{
		QString text;
		const QString& error = _pSongs->sendToYarg(getSetlist(), &text);
		error.isEmpty() ? QMessageBox::information(this, tr("Send to YARG"), text) : QMessageBox::warning(this, tr("Send to YARG"), error);
	});
	pLayoutPlay->addStretch(1);
	_pLabelSetlist = new QLabel(pPage);
	_pLabelSetlist->setObjectName("labelSetlist");
	pLayoutPlay->addWidget(_pLabelSetlist);
	pLayoutSetlist->addLayout(pLayoutPlay);
	pLayoutSetlist->addWidget(createBand(pPage));

	_pEditSetlistSearch = new QLineEdit(pPage);
	_pEditSetlistSearch->setObjectName("editSetlistSearch");
	_pEditSetlistSearch->setPlaceholderText(tr("Add a song: title or artist..."));
	_pEditSetlistSearch->setToolTip(tr("Enter adds the first song, Esc clears the text"));
	_pEditSetlistSearch->setClearButtonEnabled(true);
	_pEditSetlistSearch->installEventFilter(this);
	connect(_pEditSetlistSearch, &QLineEdit::textChanged, this, &SongsWidget::updateSearch);
	pLayoutSongs->addWidget(_pEditSetlistSearch);
	_pSearchResults = new SongCards(_pSongs, MAX_RESULTS, pPage);
	_pSearchResults->setObjectName("setlistSearchResults");
	_pSearchResults->hide();
	connect(_pSearchResults, &SongCards::signalAdd, this, [this](const QString& songId) {addToSetlist(songId);});
	connect(_pSearchResults, &SongCards::signalTechnique, this, &SongsWidget::onTechniqueClicked);
	connect(_pSearchResults, &SongCards::signalClicked, this, [this](const QString& songId) {_pSongs->setSelection(QStringList(songId));});
	pLayoutSongs->addWidget(_pSearchResults);

	// Seen from the drum kit
	_pNext = new QWidget(pPage);
	_pNext->setObjectName("nextSong");
	QHBoxLayout* pLayoutCover = new QHBoxLayout(_pNext);
	pLayoutCover->setContentsMargins(0, 8, 0, 8);
	pLayoutCover->setSpacing(12);
	_pLabelNextCover = new QLabel(_pNext);
	_pLabelNextCover->setObjectName("labelNextSongCover");
	_pLabelNextCover->setFixedSize(NEXT_COVER_SIZE, NEXT_COVER_SIZE);
	_pLabelNextCover->setAlignment(Qt::AlignCenter);
	pLayoutCover->addWidget(_pLabelNextCover, 0, Qt::AlignTop);
	QVBoxLayout* pLayoutNext = new QVBoxLayout();
	pLayoutNext->setSpacing(0);
	pLayoutCover->addLayout(pLayoutNext, 1);
	_pLabelNext = new QLabel(_pNext);
	_pLabelNext->setObjectName("labelNextSong");
	_pLabelNext->setTextFormat(Qt::RichText);
	Songs::connectLinks(_pLabelNext, [this](const QString& songId) {emit _pSongs->signalSongClicked(songId);});
	_pLabelNext->setWordWrap(true);
	QFont font = _pLabelNext->font();
	font.setPointSizeF(font.pointSizeF()*2.6);
	font.setBold(true);
	_pLabelNext->setFont(font);
	_pLabelNextInfo = new QLabel(_pNext);
	_pLabelNextInfo->setObjectName("labelNextSongInfo");
	_pLabelNextInfo->setTextFormat(Qt::PlainText);
	font.setPointSizeF(font.pointSizeF()*0.55);
	font.setBold(false);
	_pLabelNextInfo->setFont(font);
	pLayoutNext->addWidget(_pLabelNextInfo);
	pLayoutNext->addWidget(_pLabelNext);
	pLayoutNext->addStretch(1);
	pLayoutSongs->addWidget(_pNext);

	_pTreeSetlist = createTree("treeSetlist", {QString(), tr("Song"), tr("Contains"), tr("Key"), tr("Tempo"), tr("Note"), tr("Length"), tr("Result")}, pPage);
	_pTreeSetlist->setItemDelegate(new SongDelegate(_pSongs, SETLIST_SONG, -1, _pTreeSetlist));
	_pTreeSetlist->viewport()->installEventFilter(this);
	_pTreeSetlist->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	_pTreeSetlist->header()->setSectionResizeMode(SETLIST_SONG, QHeaderView::Stretch);
	_pTreeSetlist->setDragDropMode(QAbstractItemView::InternalMove);
	_pTreeSetlist->setDefaultDropAction(Qt::MoveAction);
	_pTreeSetlist->setToolTip(tr("Move the songs with the mouse to change their order"));
	connect(_pTreeSetlist->model(), &QAbstractItemModel::rowsRemoved, this, [this]() {onItemsMoved();}, Qt::QueuedConnection);
	pLayoutSongs->addWidget(_pTreeSetlist, 1);
	QHBoxLayout* pLayoutRemove = new QHBoxLayout();
	_pButtonRemove = createButton("buttonRemoveFromSetlist", tr("Remove the Song"), tr("Remove the selected songs from the setlist"), pLayoutRemove);
	connect(_pButtonRemove, &QPushButton::clicked, this, [this]() {removeItems();});
	pLayoutRemove->addStretch(1);
	_pButtonSheet = createButton("buttonRehearsalSheet", tr("Print for the Band..."), tr("One page for each musician: the order of the songs, their keys, their tempos and the notes"), pLayoutRemove);
	connect(_pButtonSheet, &QPushButton::clicked, this, [this]() {emit signalPrintRehearsal(getSetlist());});
	pLayoutSongs->addWidget(createRehearsalSong(pPage));
	connect(_pTreeSetlist, &QTreeWidget::itemSelectionChanged, this, &SongsWidget::updateRehearsalSong);
	pLayoutSongs->addLayout(pLayoutRemove);
	QAction* pActionRemove = new QAction(tr("Remove the Song"), _pTreeSetlist);
	pActionRemove->setShortcut(QKeySequence::Delete);
	pActionRemove->setShortcutContext(Qt::WidgetShortcut);
	connect(pActionRemove, &QAction::triggered, this, [this]() {removeItems();});
	_pTreeSetlist->addAction(pActionRemove);
	_pTreeSetlist->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(_pTreeSetlist, &QWidget::customContextMenuRequested, this, [this, pActionRemove](const QPoint& position)
	{
		const QList<QTreeWidgetItem*>& items = _pTreeSetlist->selectedItems();
		if (!items.isEmpty())
		{
			QMenu menu;
			menu.setObjectName("menuSetlistSong");
			if (items.size()==1)
			{
				const QString songId = items[0]->data(SETLIST_SONG, ROLE_ID).toString();
				fillSongMenu(&menu, songId);
				menu.addAction(tr("Show in Songs"), this, [this, songId]() {showInList(songId);})->setObjectName("actionShowInSongs");
				const int index = _pTreeSetlist->indexOfTopLevelItem(items[0]);
				menu.addAction(Icons::get(Icons::BAND), tr("Rehearse from This Song"), this, [this, index]() {emit signalRehearse(getSetlist(), index);})->setObjectName("actionRehearseFrom");
				menu.addSeparator();
			}
			menu.addAction(pActionRemove);
			menu.exec(_pTreeSetlist->viewport()->mapToGlobal(position));
		}
	});

	_pSetlistSuggestions = new SongCards(_pSongs, 2, pPage);
	_pSetlistSuggestions->setObjectName("setlistSuggestions");
	_pSetlistSuggestions->setTitle(tr("Goes well with this setlist"));
	connect(_pSetlistSuggestions, &SongCards::signalAdd, this, [this](const QString& songId) {addToSetlist(songId);});
	connect(_pSetlistSuggestions, &SongCards::signalTechnique, this, &SongsWidget::onTechniqueClicked);
	connect(_pSetlistSuggestions, &SongCards::signalClicked, this, [this](const QString& songId) {_pSongs->setSelection(QStringList(songId));});
	pLayoutSongs->addWidget(_pSetlistSuggestions);
	return pPage;
}

void SongsWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	_pSongs->use();
	updateSongs();
	updateSetlists();
}

bool SongsWidget::eventFilter(QObject* pObject, QEvent* pEvent)
{
	QWidget* pWidget = qobject_cast<QWidget*>(pObject);
	// Created one after the other
	for (const auto& tree : {std::make_pair(_pTree, int(COLUMN_SONG)), std::make_pair(_pTreeSetlist, int(SETLIST_SONG))})
	{
		if (tree.first && pObject==tree.first->viewport())
		{
			return handleTags(tree.first, tree.second, pEvent) || QWidget::eventFilter(pObject, pEvent);
		}
	}
	if (pObject==_pEditSetlistSearch && pEvent->type()==QEvent::KeyPress)
	{
		const int key = static_cast<QKeyEvent*>(pEvent)->key();
		if ((key==Qt::Key_Return || key==Qt::Key_Enter) && !_pSearchResults->getCards().empty())
		{
			addToSetlist(_pSearchResults->getVisibleIds()[0]);
			_pEditSetlistSearch->selectAll(); // The next song can be typed now
			return true;
		}
		if (key==Qt::Key_Escape && !_pEditSetlistSearch->text().isEmpty())
		{
			_pEditSetlistSearch->clear();
			return true;
		}
	}
	if (pEvent->type()==QEvent::Wheel && pWidget && !pWidget->hasFocus())
	{
		pEvent->ignore();
		return true;
	}
	return QWidget::eventFilter(pObject, pEvent);
}

void SongsWidget::onFilterChanged()
{
	if (_bUpdating)
	{
		return;
	}
	SongAnalysis::Filter filter;
	filter.kind = _pButtonsKind->checkedId();
	filter.search = _pEditSearch->text();
	filter.style = _pComboStyle->currentIndex()>0 ? _pComboStyle->currentText() : QString();
	filter.drums = _pComboDrums->currentIndex()-1;
	filter.tempo = _pComboTempo->currentIndex()-1;
	filter.length = _pComboLength->currentIndex()-1;
	for (size_t i=0; i<_contains.size(); ++i)
	{
		filter.contains[i] = _contains[i]->checkedId();
	}
	filter.elite = _pElite->checkedId();
	filter.days = _pComboDays->currentData().toInt();
	filter.kit = _pComboKit->currentIndex()>0 ? _pComboKit->currentText() : QString();
	_pSongs->setFilter(filter);
}

bool SongsWidget::handleTags(QTreeWidget* pTree, int songColumn, QEvent* pEvent)
{
	const QEvent::Type type = pEvent->type();
	if (type!=QEvent::MouseMove && type!=QEvent::MouseButtonPress && type!=QEvent::MouseButtonRelease && type!=QEvent::MouseButtonDblClick)
	{
		return false;
	}
	const QMouseEvent* pMouse = static_cast<QMouseEvent*>(pEvent);
	const QPoint position = pMouse->position().toPoint();
	const QModelIndex index = pTree->indexAt(position);
	int technique = -1;
	if (index.isValid() && index.column()==songColumn)
	{
		QStyleOptionViewItem option;
		option.initFrom(pTree);
		option.rect = pTree->visualRect(index);
		technique = static_cast<SongDelegate*>(pTree->itemDelegate())->getTags(option, index).find(position);
	}
	if (_bTagPressed && (type==QEvent::MouseButtonRelease || (type==QEvent::MouseMove && pMouse->buttons()!=Qt::NoButton)))
	{
		_bTagPressed = type!=QEvent::MouseButtonRelease; // The whole click is hidden: otherwise a small move selects the rows
		return true;
	}
	_bTagPressed = false;
	if (type==QEvent::MouseMove)
	{
		if (technique>=0 && pMouse->buttons()==Qt::NoButton)
		{
			pTree->viewport()->setCursor(Qt::PointingHandCursor);
		}
		else
		{
			pTree->viewport()->unsetCursor();
		}
		return false;
	}
	if (technique<0 || type==QEvent::MouseButtonRelease || pMouse->button()!=Qt::LeftButton || pMouse->modifiers()!=Qt::NoModifier)
	{
		return false;
	}
	_bTagPressed = true;
	if (type==QEvent::MouseButtonPress)
	{
		QMetaObject::invokeMethod(this, [this, technique]() {onTechniqueClicked(technique);}, Qt::QueuedConnection); // The list is made again
	}
	return true; // The song is not selected
}

void SongsWidget::onTechniqueClicked(int technique)
{
	_pTabs->setCurrentIndex(0);
	_pSongs->toggleTechnique(technique);
}

void SongsWidget::setFilter(const SongAnalysis::Filter& filter) {_pSongs->setFilter(filter);}

void SongsWidget::sort(int column, bool bAscending) {_pTree->sortByColumn(column, bAscending ? Qt::AscendingOrder : Qt::DescendingOrder);}

/// They display the filter, which can be changed somewhere else
void SongsWidget::updateCombos()
{
	const SongAnalysis::Filter& filter = _pSongs->getFilter();
	const auto fill = [](QComboBox* pCombo, const QStringList& texts, const QString& current)
	{
		const QString first = pCombo->itemText(0);
		QStringList all(first);
		all << texts;
		if (!current.isEmpty() && !texts.contains(current, Qt::CaseInsensitive))
		{
			all << current;
		}
		pCombo->clear();
		pCombo->addItems(all);
		pCombo->setCurrentIndex(current.isEmpty() ? 0 : std::max(0, pCombo->findText(current, Qt::MatchFixedString)));
	};
	_pButtonsKind->button(filter.kind)->setChecked(true);
	std::map<QString, QString> styles;
	for (const auto& song : _pSongs->getHistory().getData().songs)
	{
		if (!song.second.style.isEmpty() && !song.second.isTraining() && (song.second.hasNotes() || filter.drums==SongAnalysis::WITHOUT_DRUMS))
		{
			styles.insert({song.second.style.toCaseFolded(), song.second.style});
		}
	}
	QStringList names;
	for (const auto& style : styles)
	{
		names << style.second;
	}
	fill(_pComboStyle, names, filter.style);
	fill(_pComboKit, _pSongs->getHistory().getKits(), filter.kit);
	_pComboDrums->setCurrentIndex(filter.drums+1);
	_pComboTempo->setCurrentIndex(filter.tempo+1);
	_pComboLength->setCurrentIndex(filter.length+1);
	for (size_t i=0; i<_contains.size(); ++i)
	{
		_contains[i]->button(filter.contains[i])->setChecked(true);
	}
	if (QAbstractButton* pButton = _pElite->button(filter.elite))
	{
		pButton->setChecked(true);
	}
	const int containsCount = filter.getContainsCount();
	_pButtonContains->setText(containsCount>0 ? tr("Contains: %1").arg(containsCount) : tr("Contains"));
	_pComboDays->setCurrentIndex(std::max(0, _pComboDays->findData(filter.days)));
	if (_pEditSearch->text()!=filter.search)
	{
		_pEditSearch->setText(filter.search);
	}
}

void SongsWidget::updateSongs()
{
	if (!isVisible())
	{
		return;
	}
	_listRevision = _pSongs->getHistory().getRevision();
	_bUpdating = true;
	updateCombos();
	SongAnalysis::Filter filter = _pSongs->getFilter();
	filter.today = QDate::currentDate();
	const SongHistory::Data& data = _pSongs->getHistory().getData();
	const std::vector<SongAnalysis::Song>& songs = _pSongs->getSongs(filter);
	const QStringList selection = _pSongs->getSelection();

	_pTree->setUpdatesEnabled(false);
	_pTree->clear();
	_pTree->setSortingEnabled(false); // After clear(): it computes the width of the columns with all the rows
	int playCount = 0;
	int playedCount = 0;
	const QColor newColor = SongCards::getNewColor(palette());
	const bool bContains = filter.getContainsCount()>int(filter.elite!=SongAnalysis::ANY); // The track of the song has no number to display
	QList<QTreeWidgetItem*> items;
	for (const SongAnalysis::Song& song : songs)
	{
		playCount += song.playCount;
		playedCount += song.isPlayed();
		QTreeWidgetItem* pItem = new Item();
		const auto set = [pItem](int column, const QString& text, const QVariant& value, bool bRight)
		{
			pItem->setText(column, text);
			pItem->setData(column, ROLE_SORT, value);
			if (bRight)
			{
				pItem->setTextAlignment(column, Qt::AlignRight|Qt::AlignVCenter);
			}
		};
		const double UNKNOWN_LEVEL = 1000; // After the other ones
		set(COLUMN_SONG, song.pSong->title, song.pSong->title.toCaseFolded(), false);
		pItem->setData(COLUMN_SONG, ROLE_ID, song.pSong->id);
		pItem->setData(COLUMN_SONG, ROLE_ARTIST, song.pSong->artist);
		pItem->setToolTip(COLUMN_SONG, song.pSong->getName());
		if (song.best.bFullCombo)
		{
			pItem->setData(COLUMN_SONG, ROLE_NOTE, tr("full combo"));
		}
		else if (song.isNearFullCombo())
		{
			pItem->setData(COLUMN_SONG, ROLE_NOTE, song.getMissedCount()==1 ? tr("1 note from the full combo") : tr("%1 notes from the full combo").arg(song.getMissedCount()));
		}
		const double UNKNOWN_PERCENT = -1;
		set(COLUMN_BEST, song.isPlayed() ? getPercentText(song.best.percent) : song.bEstimate ? SongCards::getEstimateText(song.estimate) : QString(QChar(0x2013)), song.hasPercent() ? song.getPercent() : UNKNOWN_PERCENT, true);
		pItem->setToolTip(COLUMN_BEST, song.isPlayed() ? song.best.getText() : song.bEstimate ? tr("Probable result in Expert, with what you miss in your other songs") : tr("Not enough is known to tell how it should go"));
		const int level = qRound(song.level);
		set(COLUMN_LEVEL, song.bLevel ? (level>0 ? "+" : level<0 ? QString(QChar(0x2212)) : QString())+QString::number(std::abs(level)) : QString(QChar(0x2013)), song.bLevel ? song.level : UNKNOWN_LEVEL, true);
		if (song.bLevel && std::abs(level)>=2)
		{
			pItem->setForeground(COLUMN_LEVEL, level<0 ? COLOR_WEAK : COLOR_GOOD);
		}
		set(COLUMN_DRUMS, QString(), song.pSong->drums, false);
		pItem->setToolTip(COLUMN_DRUMS, song.pSong->drums>=0 ? tr("%1 of %2").arg(song.pSong->drums).arg(DOT_COUNT) : tr("Not known"));
		set(COLUMN_TEMPO, song.pSong->tempo>0 ? QString::number(qRound(song.pSong->tempo)) : QString(), song.pSong->tempo, true);
		set(COLUMN_STYLE, song.pSong->style, song.pSong->style.toCaseFolded(), false);
		set(COLUMN_PLAYS, QString::number(song.playCount), song.playCount, true);
		const int days = song.isPlayed() ? int(song.last.date().daysTo(filter.today)) : 0;
		set(COLUMN_LAST, !song.isPlayed() ? tr("not played") : days<=0 ? tr("today") : days==1 ? tr("yesterday") : days<60 ? tr("%1 days").arg(days) : tr("%1 months").arg(days/30), song.isPlayed() ? double(song.last.toMSecsSinceEpoch()) : 0., false);
		if (song.isPlayed())
		{
			pItem->setToolTip(COLUMN_LAST, QLocale().toString(song.last, QLocale::ShortFormat));
		}
		else
		{
			pItem->setForeground(COLUMN_BEST, newColor);
			pItem->setForeground(COLUMN_LAST, newColor);
			pItem->setForeground(COLUMN_WEAK, COLOR_WEAK);
		}
		if (days>=SongAnalysis::FORGOTTEN_DAYS)
		{
			pItem->setForeground(COLUMN_LAST, palette().brush(QPalette::Disabled, QPalette::Text));
		}
		const QString weakPoint = song.weakCount>0 ? tr("%1, %2 times").arg(song.weakPoint).arg(song.weakCount) : song.weakPoint;
		set(COLUMN_WEAK, weakPoint, song.weakPoint.isEmpty() ? QString(QChar(0xFFFF)) : song.weakPoint, false);
		pItem->setToolTip(COLUMN_WEAK, weakPoint);
		QStringList contents;
		double rate = -1;
		for (int i=0; i<SongTechniques::COUNT; ++i)
		{
			if (filter.contains[size_t(i)]==SongAnalysis::ANY || filter.contains[size_t(i)]==SongAnalysis::WITHOUT)
			{
				continue;
			}
			contents << tr("%1 %2").arg(SongTechniques::getName(i)).arg(song.pSong->techniques.get(i));
			rate = rate<0 ? song.pSong->techniques.getRate(i, song.pSong->length) : rate; // A long song is not the first one only because it is long
		}
		set(COLUMN_CONTAINS, contents.join(", "), rate, false);
		if (bContains)
		{
			pItem->setToolTip(COLUMN_CONTAINS, song.pSong->techniques.getTexts().join("\n"));
		}
		items << pItem;
	}
	_pTree->addTopLevelItems(items);
	_pTree->setSortingEnabled(true);
	for (QTreeWidgetItem* pItem : selection.isEmpty() ? QList<QTreeWidgetItem*>() : items)
	{
		pItem->setSelected(selection.contains(pItem->data(COLUMN_SONG, ROLE_ID).toString()));
	}
	_pTree->setUpdatesEnabled(true);
	const bool bPlayed = filter.kind==SongAnalysis::PLAYED;
	for (int column : {COLUMN_LEVEL, COLUMN_PLAYS})
	{
		_pTree->setColumnHidden(column, !bPlayed);
	}
	_pTree->setColumnHidden(COLUMN_WEAK, bContains);
	_pTree->setColumnHidden(COLUMN_CONTAINS, !bContains);
	const QLocale locale;
	_pLabelCount->setText(bPlayed ? tr("%1 songs, %2 plays").arg(locale.toString(int(songs.size())), locale.toString(playCount))
		: filter.kind==SongAnalysis::ALL ? tr("%1 songs, %2 played").arg(locale.toString(int(songs.size())), locale.toString(playedCount)) : tr("%1 songs").arg(locale.toString(int(songs.size()))));
	_pStyles->setGroups(bPlayed ? SongAnalysis::getStyles(songs) : std::vector<SongAnalysis::Group>());
	_pTempos->setGroups(bPlayed ? SongAnalysis::getTempos(songs) : std::vector<SongAnalysis::Group>());
	if (!_pSongs->getHistory().isReading())
	{
		_pLabelMessage->setText(data.plays.empty() ? (data.songs.empty() ? tr("No song yet: play one in YARG until its end. If YARG is on another computer, choose its folder in the settings.") : tr("No song played yet: play one in YARG until its end.")) : QString());
		_pLabelMessage->setVisible(!_pLabelMessage->text().isEmpty());
	}
	_pButtonAdd->setEnabled(!getSelectedIds().isEmpty());
	_bUpdating = false;
	onSelectionChanged(); // Some songs may be hidden by the filter
}

QStringList SongsWidget::getSelectedIds() const
{
	QStringList ids;
	const bool bSelection = _pTree->selectionModel()->hasSelection();
	for (int i=0; bSelection && i<_pTree->topLevelItemCount(); ++i)
	{
		const QTreeWidgetItem* pItem = _pTree->topLevelItem(i);
		if (pItem->isSelected())
		{
			ids << pItem->data(COLUMN_SONG, ROLE_ID).toString();
		}
	}
	return ids;
}

void SongsWidget::onSelectionChanged()
{
	if (!_bUpdating)
	{
		const QStringList& ids = getSelectedIds();
		_pButtonAdd->setEnabled(!ids.isEmpty());
		_pButtonSimilar->setEnabled(ids.size()==1 || _pButtonSimilar->isChecked());
		_pSongs->setSelection(ids);
		updateSuggestions();
	}
}

void SongsWidget::updateSuggestions()
{
	if (!isVisible() || _bUpdating)
	{
		return;
	}
	const SongHistory::Data& data = _pSongs->getHistory().getData();
	const SongAnalysis::Profile& profile = _pSongs->getProfile();
	const SongAnalysis::Filter& filter = _pSongs->getFilter();
	const QStringList& ids = getSelectedIds();
	const SongHistory::Song* pSong = _pButtonSimilar->isChecked() && ids.size()==1 ? data.find(ids[0]) : nullptr;
	std::vector<SongCards::Card> cards;
	const bool bVisible = pSong || (filter.kind!=SongAnalysis::PLAYED && !data.songs.empty());
	if (bVisible)
	{
		for (const SongAnalysis::Suggestion& suggestion : pSong ? SongAnalysis::findSimilar(data, profile, ids, MAX_SUGGESTIONS, filter.kind) : SongAnalysis::findToProgress(data, profile, filter, MAX_SUGGESTIONS))
		{
			cards.push_back(SongCards::createCard(suggestion));
		}
	}
	_pSuggestions->setTitle(pSong ? tr("Songs like %1").arg(pSong->title) : tr("Songs to progress"));
	_pSuggestions->setCards(cards, pSong ? (pSong->beats.rows.empty() ? tr("The notes of this song can not be read.") : tr("No other song has the same rhythms."))
		: !profile.isValid() ? tr("Play %1 songs in YARG: eProDrums will tell how the other ones should go, and which ones to try.").arg(int(SongAnalysis::Profile::MIN_SONGS))
		: tr("No new song is at your level, with the choices of this list."));
	_pSuggestions->setVisible(bVisible);
}

/// The song is selected in the list, which can hide it now
void SongsWidget::showSong(const QString& songId)
{
	for (int i=0; i<_pTree->topLevelItemCount(); ++i)
	{
		QTreeWidgetItem* pItem = _pTree->topLevelItem(i);
		if (pItem->data(COLUMN_SONG, ROLE_ID).toString()==songId)
		{
			_pTree->setCurrentItem(pItem);
			_pTree->scrollToItem(pItem);
			return;
		}
	}
	_pTree->clearSelection();
	_pSongs->setSelection(QStringList(songId));
}

void SongsWidget::showInList(const QString& songId)
{
	_pTabs->setCurrentIndex(0);
	showSong(songId);
}

void SongsWidget::fillSongMenu(QMenu* pMenu, const QString& songId)
{
	QAction* pActionScore = pMenu->addAction(Icons::get(Icons::SONG), tr("Play on Its Full Score"), this, [this, songId]() {emit _pSongs->signalScore(songId);});
	pActionScore->setObjectName("actionSongScore");
	QMenu* pMenuSetlist = pMenu->addMenu(Icons::get(Icons::ADD), tr("Add to a Setlist"));
	pMenuSetlist->setObjectName("menuSongSetlist");
	fillSetlistMenu(pMenuSetlist, QStringList(songId));
	pMenu->addAction(tr("Set as an Objective..."), this, [this, songId]() {emit _pSongs->signalObjectiveRequested(songId);})->setObjectName("actionSongObjective");
}

void SongsWidget::updateSearch()
{
	const QString text = _pEditSetlistSearch->text().simplified();
	std::vector<SongCards::Card> cards;
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
	for (const SongAnalysis::Song& song : _pSongs->searchSongs(text))
	{
		if (!pSetlist || !pSetlist->contains(song.pSong->id))
		{
			cards.push_back(SongCards::createCard(song));
		}
	}
	_pSearchResults->setCards(cards, tr("No other song with this text."));
	_pSearchResults->setVisible(!text.isEmpty());
}

void SongsWidget::addToSetlist(const QString& songId)
{
	const QString id = _pSongs->getHistory().findSetlist(getSetlist()) ? getSetlist() : _pSongs->createSetlist(QString(), {});
	_pSongs->addToSetlist(id, QStringList(songId));
}

void SongsWidget::fillSetlistMenu(QMenu* pMenu, const QStringList& songIds)
{
	pMenu->clear();
	for (const SongHistory::Setlist& setlist : _pSongs->getHistory().getSetlists())
	{
		const QString id = setlist.id;
		pMenu->addAction(setlist.name, this, [this, id, songIds]() {_pSongs->addToSetlist(id, songIds);});
	}
	pMenu->addSeparator();
	pMenu->addAction(Icons::get(Icons::ADD), tr("New Setlist"), this, [this, songIds]()
	{
		const QString id = _pSongs->createSetlist(QString(), {});
		_pSongs->addToSetlist(id, songIds);
		showSetlist(id);
	});
}

void SongsWidget::propose(int proposal, int minutes, int technique)
{
	const std::vector<SongAnalysis::Song>& songs = SongAnalysis::propose(_pSongs->getHistory().getData(), _pSongs->getFilter(), proposal, minutes, QString(), &_pSongs->getProfile(), technique);
	if (songs.empty())
	{
		QMessageBox::information(this, tr("New Setlist"), tr("There is no song for this setlist, with the current choices of the list of the songs."));
		return;
	}
	showSetlist(_pSongs->createSetlist(SongAnalysis::getProposalName(proposal, technique), songs, proposal==SongAnalysis::TECHNIQUE ? technique : -1));
}

void SongsWidget::showYargCareer(const QString& id)
{
	_pTabs->setCurrentWidget(_pCareers);
	_pCareers->showCareer(id);
}

int SongsWidget::getPage() const {return _pTabs->currentIndex();}
void SongsWidget::showPage(int page) {_pTabs->setCurrentIndex(page);}

void SongsWidget::showSetlist(const QString& id)
{
	_pTabs->setCurrentIndex(id.isEmpty() ? 0 : 1);
	const int index = _pComboSetlist->findData(id);
	if (index>=0)
	{
		_pComboSetlist->setCurrentIndex(index);
	}
}

QString SongsWidget::getSetlist() const {return _pComboSetlist->currentData().toString();}

/// The color of the text is written because a style sheet keeps the one of the previous theme
void SongsWidget::updateColors()
{
	const bool bEnabled = _pButtonRehearse->isEnabled();
	const QString style = QString("QPushButton {color: %1; background-color: rgba(%2); border: none; border-radius: 4px; padding: 5px 10px;} QPushButton:hover {background-color: rgba(%3);}")
		.arg(palette().color(bEnabled ? QPalette::Active : QPalette::Disabled, QPalette::WindowText).name(), bEnabled ? "34, 197, 94, 70" : "128, 128, 128, 40", bEnabled ? "34, 197, 94, 110" : "128, 128, 128, 40");
	if (_pButtonRehearse->styleSheet()!=style)
	{
		_pButtonRehearse->setStyleSheet(style);
	}
}

void SongsWidget::changeEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::PaletteChange && _pButtonRehearse)
	{
		updateColors();
	}
	QWidget::changeEvent(pEvent);
}

void SongsWidget::updateSetlists()
{
	const std::vector<SongHistory::Setlist>& setlists = _pSongs->getHistory().getSetlists();
	QString id = getSetlist();
	_bUpdating = true;
	_pComboSetlist->clear();
	for (const SongHistory::Setlist& setlist : setlists)
	{
		_pComboSetlist->addItem(setlist.name, setlist.id);
	}
	_pComboSetlist->setCurrentIndex(std::max(setlists.empty() ? -1 : 0, _pComboSetlist->findData(id)));
	_pComboSetlist->setEnabled(!setlists.empty());
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());

	std::set<QString> selected;
	for (const QTreeWidgetItem* pItem : _pTreeSetlist->selectedItems())
	{
		selected.insert(pItem->data(SETLIST_SONG, ROLE_ID).toString());
	}
	_pTreeSetlist->clear();
	const int next = pSetlist && pSetlist->bStarted ? pSetlist->getNext() : -1;
	bool bExact = true;
	QStringList ids;
	bool bResults = pSetlist && pSetlist->bStarted;
	for (size_t i=0; pSetlist && i<pSetlist->items.size(); ++i)
	{
		ids << pSetlist->items[i].songId;
		bResults = bResults || pSetlist->items[i].percent>=0;
	}
	_bSetlistDirty = !_pTreeSetlist->isVisible();
	std::map<QString, SongAnalysis::Song> songs;
	if (!bResults && !ids.isEmpty() && !_bSetlistDirty)
	{
		SongAnalysis::Filter filter;
		filter.kind = SongAnalysis::ALL;
		filter.songIds = ids;
		for (const SongAnalysis::Song& song : _pSongs->getSongs(filter))
		{
			songs[song.pSong->id] = song;
		}
	}
	const int technique = pSetlist ? pSetlist->technique : -1;
	_pTreeSetlist->setColumnHidden(SETLIST_CONTAINS, technique<0);
	_pTreeSetlist->headerItem()->setText(SETLIST_CONTAINS, SongTechniques::getName(technique));
	const auto isUsed = [pSetlist](const std::function<bool(const SongHistory::Setlist::Item&)>& check) {return pSetlist && std::any_of(pSetlist->items.begin(), pSetlist->items.end(), check);};
	_pTreeSetlist->setColumnHidden(SETLIST_KEY, !isUsed([](const SongHistory::Setlist::Item& item) {return item.key!=0;}));
	_pTreeSetlist->setColumnHidden(SETLIST_SPEED, !isUsed([](const SongHistory::Setlist::Item& item) {return item.speed!=100;}));
	_pTreeSetlist->setColumnHidden(SETLIST_NOTE, !isUsed([](const SongHistory::Setlist::Item& item) {return !item.note.isEmpty();}));
	_pTreeSetlist->headerItem()->setText(SETLIST_RESULT, bResults ? tr("Result") : tr("Best"));
	for (size_t i=0; pSetlist && i<pSetlist->items.size(); ++i)
	{
		const SongHistory::Setlist::Item& item = pSetlist->items[i];
		QTreeWidgetItem* pItem = new QTreeWidgetItem(_pTreeSetlist);
		pItem->setFlags((pItem->flags()|Qt::ItemIsDragEnabled) & ~Qt::ItemIsDropEnabled);
		pItem->setText(SETLIST_NUMBER, item.percent>=0 ? QString(QChar(0x2713)) : int(i)==next ? QString(QChar(0x25B6)) : QString::number(i+1));
		pItem->setText(SETLIST_SONG, item.title);
		pItem->setData(SETLIST_SONG, ROLE_ARTIST, item.artist);
		pItem->setData(SETLIST_SONG, ROLE_ID, item.songId);
		pItem->setText(SETLIST_LENGTH, item.length>0 ? getLengthText(item.length) : QString());
		pItem->setText(SETLIST_KEY, item.key==0 ? QString() : MusicKey::getText(getSongKey ? getSongKey(item.songId) : int(MusicKey::UNKNOWN), item.key));
		pItem->setToolTip(SETLIST_KEY, MusicKey::getToneText(item.key));
		pItem->setText(SETLIST_SPEED, item.speed==100 ? QString() : tr("%1 %").arg(item.speed));
		pItem->setText(SETLIST_NOTE, fontMetrics().elidedText(item.note, Qt::ElideRight, NOTE_WIDTH));
		pItem->setToolTip(SETLIST_NOTE, item.note.toHtmlEscaped());
		pItem->setText(SETLIST_RESULT, item.percent>=0 ? getPercentText(item.percent) : QString());
		if (const SongHistory::Song* pSong = technique>=0 ? _pSongs->getHistory().getData().find(item.songId) : nullptr)
		{
			const int count = pSong->techniques.get(technique);
			pItem->setText(SETLIST_CONTAINS, count==SongTechniques::UNKNOWN ? QString("?") : QString::number(count));
		}
		const auto itSong = songs.find(item.songId);
		if (itSong!=songs.end() && itSong->second.hasPercent())
		{
			const SongAnalysis::Song& song = itSong->second;
			pItem->setText(SETLIST_RESULT, song.isPlayed() ? getPercentText(song.best.percent) : SongCards::getEstimateText(song.estimate));
			if (!song.isPlayed())
			{
				pItem->setForeground(SETLIST_RESULT, SongCards::getNewColor(palette()));
			}
		}
		pItem->setSelected(selected.count(item.songId)>0);
		bExact = bExact && item.length>0;
		if (item.percent>=0)
		{
			pItem->setForeground(SETLIST_NUMBER, COLOR_GOOD);
		}
		else if (int(i)==next)
		{
			QFont font = pItem->font(SETLIST_SONG);
			font.setBold(true);
			pItem->setFont(SETLIST_SONG, font);
		}
	}
	_pNext->setVisible(next>=0);
	if (next>=0)
	{
		const SongHistory::Setlist::Item& item = pSetlist->items[size_t(next)];
		_pLabelNextInfo->setText(tr("Next song, %1 of %2").arg(next+1).arg(pSetlist->items.size()));
		_pLabelNext->setText(Songs::toLink(item.songId, item.title, item.title)+(item.artist.isEmpty() ? QString() : "<br>"+item.artist.toHtmlEscaped()));
	}
	updateNextCover();
	const bool bSongs = pSetlist && !pSetlist->items.empty();
	const bool bStarted = pSetlist && pSetlist->bStarted;
	_pButtonStart->setText(bStarted ? tr("Stop") : tr("Follow in eProDrums"));
	_pButtonStart->setIcon(Icons::get(bStarted ? Icons::STOP : Icons::PLAY));
	for (QPushButton* pButton : {_pButtonRehearse, _pButtonStart, _pButtonSend, _pButtonRemove, _pButtonSheet})
	{
		pButton->setEnabled(bSongs);
	}
	updateColors();
	_pButtonRename->setEnabled(pSetlist!=nullptr);
	_pButtonDelete->setEnabled(pSetlist!=nullptr);
	const int minutes = pSetlist ? int(std::ceil(pSetlist->getLength()/60)) : 0;
	_pLabelSetlist->setText(!pSetlist ? tr("No setlist yet") : pSetlist->items.empty() ? tr("Add songs with the field above, or from the list of the songs")
		: (bExact ? tr("%1 songs, %2 min") : tr("%1 songs, more than %2 min")).arg(pSetlist->items.size()).arg(minutes));
	updateBand();
	_bUpdating = false;
	updateRehearsalSong();

	std::vector<SongCards::Card> cards;
	if (!ids.isEmpty() && !bStarted && !_bSetlistDirty)
	{
		for (const SongAnalysis::Suggestion& suggestion : SongAnalysis::findSimilar(_pSongs->getHistory().getData(), _pSongs->getProfile(), ids, MAX_SUGGESTIONS))
		{
			cards.push_back(SongCards::createCard(suggestion));
		}
	}
	_pSetlistSuggestions->setCards(cards);
	_pSetlistSuggestions->setVisible(!cards.empty());
	updateSearch();
}

/// Who plays during a rehearsal
QWidget* SongsWidget::createBand(QWidget* pParent)
{
	_pBand = new QWidget(pParent);
	_pBand->setObjectName("widgetBand");
	WrapLayout* pLayout = new WrapLayout(_pBand);
	pLayout->setContentsMargins(0, 0, 0, 0);
	QLabel* pLabel = new QLabel(tr("Who plays in the rehearsal:"), _pBand);
	pLayout->addWidget(pLabel);
	const auto change = [this](const std::function<void(SongHistory::Setlist&)>& function)
	{
		const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
		if (pSetlist && !_bUpdating)
		{
			SongHistory::Setlist setlist = *pSetlist;
			function(setlist);
			_pSongs->getHistory().setSetlist(setlist);
		}
	};
	for (int channel : Rehearsal::getChannels())
	{
		const QString key = SoundMixer::getKey(channel);
		QCheckBox* pCheckBox = new QCheckBox(SoundMixer::getName(channel), _pBand);
		pCheckBox->setObjectName("checkBoxBand_"+key);
		pCheckBox->setToolTip(tr("A musician of the band plays it: its sound is removed from the music of the songs"));
		connect(pCheckBox, &QCheckBox::toggled, this, [change, key](bool state)
		{
			change([&key, state](SongHistory::Setlist& rSetlist)
			{
				rSetlist.band.removeAll(key);
				if (state) {rSetlist.band << key;}
			});
		});
		pLayout->addWidget(pCheckBox);
	}
	QCheckBox* pClicks = new QCheckBox(tr("Clicks during the songs"), _pBand);
	pClicks->setObjectName("checkBoxRehearsalClicks");
	pClicks->setToolTip(tr("The bar of clicks before a song is always heard"));
	connect(pClicks, &QCheckBox::toggled, this, [change](bool state) {change([state](SongHistory::Setlist& rSetlist) {rSetlist.bClicks = state;});});
	pLayout->addWidget(pClicks);
	return _pBand;
}

void SongsWidget::updateBand()
{
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
	for (int channel : Rehearsal::getChannels())
	{
		const QString key = SoundMixer::getKey(channel);
		_pBand->findChild<QCheckBox*>("checkBoxBand_"+key)->setChecked(pSetlist && pSetlist->band.contains(key));
	}
	_pBand->findChild<QCheckBox*>("checkBoxRehearsalClicks")->setChecked(pSetlist && pSetlist->bClicks);
	_pBand->setVisible(pSetlist && !pSetlist->items.empty());
}

/// Settings of the selected song for the rehearsals
QWidget* SongsWidget::createRehearsalSong(QWidget* pParent)
{
	_pRehearsalSong = new QWidget(pParent);
	_pRehearsalSong->setObjectName("widgetRehearsalSong");
	WrapLayout* pLayout = new WrapLayout(_pRehearsalSong);
	pLayout->setContentsMargins(0, 2, 0, 2);
	pLayout->addWidget(new QLabel(tr("For the rehearsal:"), _pRehearsalSong));
	_pRehearsalKey = new KeyControl("Setlist", _pRehearsalSong);
	_pRehearsalKey->setObjectName("keySetlist");
	connect(_pRehearsalKey, &KeyControl::signalChanged, this, [this](int semitones) {changeSelectedItem([semitones](SongHistory::Setlist::Item& rItem) {rItem.key = semitones;});});
	pLayout->addWidget(_pRehearsalKey);
	_pRehearsalSongKey = KeyControl::createSongKeys(_pRehearsalSong);
	_pRehearsalSongKey->setObjectName("comboSetlistSongKey");
	_pRehearsalSongKey->setToolTip(tr("Key of the song in its original version: eProDrums then shows the name of the new key"));
	_pRehearsalSongKey->setFocusPolicy(Qt::StrongFocus);
	_pRehearsalSongKey->installEventFilter(this);
	connect(_pRehearsalSongKey, &QComboBox::activated, this, [this]()
	{
		if (!_rehearsalSongId.isEmpty())
		{
			emit signalSongKey(_rehearsalSongId, _pRehearsalSongKey->currentData().toInt());
		}
	});
	pLayout->addWidget(_pRehearsalSongKey);
	_pRehearsalSpeed = new QSpinBox(_pRehearsalSong);
	_pRehearsalSpeed->setObjectName("spinBoxSetlistTempo");
	_pRehearsalSpeed->setRange(SongHistory::MIN_SPEED, SongHistory::MAX_SPEED);
	_pRehearsalSpeed->setSingleStep(Rehearsal::SPEED_STEP);
	_pRehearsalSpeed->setPrefix(tr("Tempo "));
	_pRehearsalSpeed->setSuffix(tr(" %"));
	_pRehearsalSpeed->setKeyboardTracking(false);
	_pRehearsalSpeed->setFocusPolicy(Qt::StrongFocus);
	_pRehearsalSpeed->installEventFilter(this);
	connect(_pRehearsalSpeed, &QSpinBox::valueChanged, this, [this](int value)
	{
		if (!_bUpdating)
		{
			changeSelectedItem([value](SongHistory::Setlist::Item& rItem) {rItem.speed = value;});
		}
	});
	pLayout->addWidget(_pRehearsalSpeed);
	_pRehearsalNote = new QLineEdit(_pRehearsalSong);
	_pRehearsalNote->setObjectName("editSetlistNote");
	_pRehearsalNote->setPlaceholderText(tr("Note for the band: chorus twice at the end..."));
	_pRehearsalNote->setMinimumWidth(220);
	_pRehearsalNote->setMaxLength(200);
	connect(_pRehearsalNote, &QLineEdit::editingFinished, this, &SongsWidget::saveNote);
	pLayout->addWidget(_pRehearsalNote);
	return _pRehearsalSong;
}

void SongsWidget::changeSelectedItem(const std::function<void(SongHistory::Setlist::Item&)>& change)
{
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(_rehearsalSetlistId);
	if (pSetlist)
	{
		SongHistory::Setlist setlist = *pSetlist;
		for (SongHistory::Setlist::Item& rItem : setlist.items)
		{
			if (rItem.songId==_rehearsalSongId)
			{
				change(rItem);
			}
		}
		_pSongs->getHistory().setSetlist(setlist);
	}
}

void SongsWidget::saveNote()
{
	const QString note = _pRehearsalNote->text().trimmed();
	if (_pRehearsalNote->isModified())
	{
		_pRehearsalNote->setModified(false);
		changeSelectedItem([&note](SongHistory::Setlist::Item& rItem) {rItem.note = note;});
	}
}

void SongsWidget::updateRehearsalSong()
{
	if (_bUpdating || !_pRehearsalSong)
	{
		return;
	}
	const QList<QTreeWidgetItem*>& items = _pTreeSetlist->selectedItems();
	const QString songId = items.size()==1 ? items[0]->data(SETLIST_SONG, ROLE_ID).toString() : QString();
	if (songId!=_rehearsalSongId || getSetlist()!=_rehearsalSetlistId)
	{
		saveNote(); // Of the previous song
	}
	_rehearsalSongId = songId;
	_rehearsalSetlistId = getSetlist();
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(_rehearsalSetlistId);
	const SongHistory::Setlist::Item* pItem = nullptr;
	for (size_t i=0; pSetlist && i<pSetlist->items.size(); ++i)
	{
		pItem = pSetlist->items[i].songId==songId ? &pSetlist->items[i] : pItem;
	}
	_pRehearsalSong->setVisible(pItem!=nullptr);
	if (!pItem)
	{
		return;
	}
	const bool bUpdating = _bUpdating;
	_bUpdating = true;
	const int songKey = getSongKey ? getSongKey(songId) : int(MusicKey::UNKNOWN);
	_pRehearsalKey->setSongKey(songKey);
	_pRehearsalKey->setValue(pItem->key);
	_pRehearsalSongKey->setCurrentIndex(std::max(0, _pRehearsalSongKey->findData(songKey)));
	_pRehearsalSpeed->setValue(pItem->speed);
	if (!_pRehearsalNote->isModified()) // The user is writing
	{
		_pRehearsalNote->setText(pItem->note);
	}
	_bUpdating = bUpdating;
}

void SongsWidget::updateNextCover()
{
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
	const int next = pSetlist && pSetlist->bStarted ? pSetlist->getNext() : -1;
	const SongHistory::Song* pSong = next>=0 ? _pSongs->getHistory().getData().find(pSetlist->items[size_t(next)].songId) : nullptr;
	const double ratio = devicePixelRatioF();
	QPixmap cover = _pSongs->getCovers().get(pSong ? pSong->path : QString(), int(std::lround(NEXT_COVER_SIZE*ratio)));
	cover.setDevicePixelRatio(ratio);
	_pLabelNextCover->setPixmap(cover);
	_pLabelNextCover->setVisible(!cover.isNull());
}

void SongsWidget::removeItems()
{
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
	std::set<QString> ids;
	for (const QTreeWidgetItem* pItem : _pTreeSetlist->selectedItems())
	{
		ids.insert(pItem->data(SETLIST_SONG, ROLE_ID).toString());
	}
	if (pSetlist && !ids.empty())
	{
		SongHistory::Setlist setlist = *pSetlist;
		setlist.items.erase(std::remove_if(setlist.items.begin(), setlist.items.end(), [&ids](const SongHistory::Setlist::Item& item) {return ids.count(item.songId)>0;}), setlist.items.end());
		setlist.bStarted = setlist.bStarted && setlist.getNext()>=0;
		_pSongs->getHistory().setSetlist(setlist);
	}
}

/// The list is also cleared and filled again: only another order is a change of the user
void SongsWidget::onItemsMoved()
{
	const SongHistory::Setlist* pSetlist = _pSongs->getHistory().findSetlist(getSetlist());
	if (!pSetlist || int(pSetlist->items.size())!=_pTreeSetlist->topLevelItemCount())
	{
		return;
	}
	SongHistory::Setlist setlist = *pSetlist;
	bool bMoved = false;
	for (size_t i=0; i<setlist.items.size(); ++i)
	{
		const QString id = _pTreeSetlist->topLevelItem(int(i))->data(SETLIST_SONG, ROLE_ID).toString();
		const auto it = std::find_if(pSetlist->items.begin(), pSetlist->items.end(), [&id](const SongHistory::Setlist::Item& item) {return item.songId==id;});
		if (it==pSetlist->items.end())
		{
			return;
		}
		bMoved = bMoved || setlist.items[i].songId!=id;
		setlist.items[i] = *it;
	}
	if (bMoved)
	{
		_pSongs->getHistory().setSetlist(setlist);
	}
}
