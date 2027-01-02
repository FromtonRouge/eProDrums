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
#include "ExerciseTree.h"
#include "ExerciseReportView.h"
#include "ExerciseStats.h"
#include "Exercises.h"
#include "Icons.h"

#include <QtCore/QMimeData>
#include <QtCore/QRegularExpression>
#include <QtCore/QSignalBlocker>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDragEnterEvent>
#include <QtGui/QDragMoveEvent>
#include <QtGui/QDropEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QPainter>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QStyledItemDelegate>
#include <QtWidgets/QTreeWidgetItemIterator>

namespace
{
	enum Role {ROLE_ID = Qt::UserRole, ROLE_FOLDER, ROLE_GRADE, ROLE_DONE, ROLE_TEXT, ROLE_EXPANDED, ROLE_PROVIDED, ROLE_TIP};
	enum Column {COLUMN_NAME, COLUMN_RESULT, COLUMN_COUNT};
	const int ICON_SIZE(16);
	const int BAR_HEIGHT(3);

	/**
	 * Color of the result behind an exercise, and progress bar under the result of a folder.
	 */
	class ResultDelegate : public QStyledItemDelegate
	{
	public:
		explicit ResultDelegate(QObject* pParent): QStyledItemDelegate(pParent) {}

		virtual void paint(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) const
		{
			const QModelIndex first = index.siblingAtColumn(COLUMN_NAME);
			const int grade = first.data(ROLE_GRADE).toInt();
			if (grade!=ExerciseReport::NOT_PLAYED && (option.state & QStyle::State_Selected)==0)
			{
				QColor color = ExerciseReportView::getColor(ExerciseReport::Grade(grade));
				color.setAlpha(60);
				pPainter->fillRect(option.rect.adjusted(0, 1, 0, 0), color);
			}
			QStyledItemDelegate::paint(pPainter, option, index);
			if (index.column()==COLUMN_RESULT && first.data(ROLE_FOLDER).toBool() && !index.data().toString().isEmpty())
			{
				QRectF bar = QRectF(option.rect).adjusted(4, option.rect.height()-BAR_HEIGHT, -4, -1);
				QColor color = ExerciseReportView::getColor(ExerciseReport::NOT_PLAYED);
				color.setAlpha(90);
				pPainter->fillRect(bar, color);
				bar.setWidth(bar.width()*first.data(ROLE_DONE).toDouble());
				pPainter->fillRect(bar, ExerciseReportView::getColor(ExerciseReport::DONE));
			}
		}
	};

	/// Without the accents and the capital letters
	QString toSearchText(const QString& text)
	{
		QString result;
		for (const QChar& c : text.normalized(QString::NormalizationForm_D))
		{
			if (c.category()!=QChar::Mark_NonSpacing)
			{
				result += c;
			}
		}
		return result.toCaseFolded();
	}

	/// @return Exercises of another program, for example the file explorer
	QStringList getFiles(const QMimeData* pData)
	{
		QStringList paths;
		for (const QUrl& url : pData->urls())
		{
			if (url.isLocalFile() && Exercises::isExerciseFile(url.toLocalFile()))
			{
				paths << url.toLocalFile();
			}
		}
		return paths;
	}
}

ExerciseTree::ExerciseTree(QWidget* pParent): QTreeWidget(pParent),
	_current(ExerciseList::ROOT),
	_stateFilter(ALL)
{
	setColumnCount(COLUMN_COUNT);
	header()->hide();
	header()->setStretchLastSection(false);
	header()->setMinimumSectionSize(0);
	header()->setSectionResizeMode(COLUMN_NAME, QHeaderView::Stretch);
	header()->setSectionResizeMode(COLUMN_RESULT, QHeaderView::ResizeToContents);
	setIconSize(QSize(ICON_SIZE, ICON_SIZE));
	setAllColumnsShowFocus(true);
	setItemDelegate(new ResultDelegate(this));
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setEditTriggers(QAbstractItemView::NoEditTriggers);
	setDragDropMode(QAbstractItemView::InternalMove);
	setUniformRowHeights(true);
	setIndentation(fontMetrics().height()+2);
	for (auto pSignal : {&QTreeWidget::itemExpanded, &QTreeWidget::itemCollapsed})
	{
		connect(this, pSignal, this, [this](QTreeWidgetItem* pItem)
		{
			if (!isFiltered())
			{
				const QSignalBlocker blocker(this);
				pItem->setData(0, ROLE_EXPANDED, pItem->isExpanded());
			}
		});
	}
}

ExerciseTree::~ExerciseTree()
{
}

int ExerciseTree::getId(const QTreeWidgetItem* pItem)
{
	return pItem ? pItem->data(0, ROLE_ID).toInt() : ExerciseList::ROOT;
}

bool ExerciseTree::isFolder(const QTreeWidgetItem* pItem)
{
	return !pItem || pItem->data(0, ROLE_FOLDER).toBool();
}

QTreeWidgetItem* ExerciseTree::findItem(int id) const
{
	for (QTreeWidgetItemIterator it(const_cast<ExerciseTree*>(this)); *it; ++it)
	{
		if (getId(*it)==id)
		{
			return *it;
		}
	}
	return nullptr;
}

std::vector<int> ExerciseTree::getSelectedIds() const
{
	std::vector<int> ids;
	for (QTreeWidgetItemIterator it(const_cast<ExerciseTree*>(this)); *it; ++it)
	{
		bool bInside = false;
		for (const QTreeWidgetItem* pParent=(*it)->parent(); pParent; pParent=pParent->parent())
		{
			bInside = bInside || pParent->isSelected();
		}
		if ((*it)->isSelected() && !bInside)
		{
			ids.push_back(getId(*it));
		}
	}
	return ids;
}

void ExerciseTree::setList(const ExerciseList::Node& root)
{
	_root = root.id;
	const QSignalBlocker blocker(this);
	const int current = getId(currentItem());
	const std::vector<int> selection = getSelectedIds();
	const int scroll = verticalScrollBar()->value();
	clear();
	addItems(invisibleRootItem(), root);
	if (QTreeWidgetItem* pItem = findItem(current))
	{
		setCurrentItem(pItem, 0, QItemSelectionModel::NoUpdate);
	}
	for (int id : selection)
	{
		if (QTreeWidgetItem* pItem = findItem(id))
		{
			pItem->setSelected(true);
		}
	}
	updateFonts();
	updateResults(); // And the filter
	doItemsLayout();
	verticalScrollBar()->setValue(scroll);
}

void ExerciseTree::addItems(QTreeWidgetItem* pParent, const ExerciseList::Node& folder)
{
	for (const ExerciseList::Node::Ptr& pNode : folder.children)
	{
		QTreeWidgetItem* pItem = new QTreeWidgetItem(pParent, QStringList(pNode->name));
		pItem->setData(0, ROLE_ID, pNode->id);
		pItem->setData(0, ROLE_FOLDER, pNode->bFolder);
		pItem->setData(0, ROLE_PROVIDED, !pNode->provided.isEmpty());
		updateIcon(pItem);
		pItem->setData(0, ROLE_TIP, (pNode->path.isEmpty() ? pNode->name : pNode->name+"\n"+QDir::toNativeSeparators(pNode->path)).toHtmlEscaped().replace('\n', "<br>").prepend("<p>").append("</p>"));
		pItem->setToolTip(0, pItem->data(0, ROLE_TIP).toString());
		pItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | (pNode->bFolder ? Qt::ItemIsDropEnabled : Qt::NoItemFlags));
		pItem->setData(0, ROLE_TEXT, toSearchText(pNode->bFolder ? pNode->name : pNode->name+"\n"+pNode->getTexts().instructions));
		pItem->setData(0, ROLE_EXPANDED, pNode->bExpanded);
		addItems(pItem, *pNode);
		pItem->setExpanded(pNode->bExpanded); // After its children
	}
}

void ExerciseTree::setResults(const std::map<int, Result>& results)
{
	_results = results;
	updateResults();
	if (QTreeWidgetItem* pItem = findItem(_current))
	{
		showItem(pItem); // Its color has changed
	}
}

void ExerciseTree::setStats(const std::map<int, Stats>& stats)
{
	_stats = stats;
}

void ExerciseTree::setSkipped(const std::set<int>& ids, const QString& reason)
{
	_skipped = ids;
	_skipReason = reason;
}

void ExerciseTree::setSounds(const std::set<int>& ids)
{
	if (ids==_sounds)
	{
		return;
	}
	_sounds = ids;
	const QSignalBlocker blocker(this);
	for (QTreeWidgetItemIterator it(this); *it; ++it)
	{
		updateIcon(*it);
	}
	updateResults(); // The tooltips
}

void ExerciseTree::updateResults()
{
	const QSignalBlocker blocker(this);
	updateFolder(invisibleRootItem());
	applyFilter(false);
	viewport()->update();
}

void ExerciseTree::setFilter(const QString& text, StateFilter state)
{
	const QSignalBlocker blocker(this);
	const bool bFiltered = isFiltered();
	_words = toSearchText(text).split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
	_stateFilter = state;
	setDragEnabled(!isFiltered()); // The position in the folder would not be the visible one
	applyFilter(true);
	if (bFiltered && !isFiltered())
	{
		for (QTreeWidgetItemIterator it(this); *it; ++it)
		{
			if (isFolder(*it))
			{
				(*it)->setExpanded((*it)->data(0, ROLE_EXPANDED).toBool());
			}
		}
		if (QTreeWidgetItem* pItem = findItem(_current))
		{
			if (!currentItem())
			{
				setCurrentItem(pItem);
			}
			showItem(pItem);
		}
	}
}

void ExerciseTree::applyFilter(bool bChanged)
{
	std::set<int> listed;
	applyFilter(invisibleRootItem(), bChanged, listed);
	_listed.swap(listed);
	if (currentItem() && currentItem()->isHidden())
	{
		setCurrentItem(nullptr); // Rename and Remove must not change something which is not visible
	}
}

/// @return true if something is visible in this folder
bool ExerciseTree::applyFilter(QTreeWidgetItem* pFolder, bool bChanged, std::set<int>& rListed)
{
	bool bVisible = false;
	for (int i=0; i<pFolder->childCount(); ++i)
	{
		QTreeWidgetItem* pItem = pFolder->child(i);
		const bool bFolder = isFolder(pItem);
		const bool bShown = bFolder ? applyFilter(pItem, bChanged, rListed) || !isFiltered() : isAccepted(pItem, bChanged);
		if (bShown && !bFolder)
		{
			rListed.insert(getId(pItem));
		}
		pItem->setHidden(!bShown);
		if (!bShown)
		{
			pItem->setSelected(false);
		}
		else if (bFolder && isFiltered())
		{
			pItem->setExpanded(true);
		}
		bVisible = bVisible || bShown;
	}
	return bVisible;
}

bool ExerciseTree::isAccepted(const QTreeWidgetItem* pItem, bool bChanged) const
{
	QString text;
	for (const QTreeWidgetItem* p=pItem; p; p=p->parent()) {text += p->data(0, ROLE_TEXT).toString()+"\n";}
	for (const QString& word : _words)
	{
		if (!text.contains(word))
		{
			return false;
		}
	}
	if (!bChanged && getId(pItem)==_current && _listed.count(_current)>0)
	{
		return true;
	}
	const int grade = pItem->data(0, ROLE_GRADE).toInt();
	if (_stateFilter!=ALL && _stateFilter!=DONE && isSkipped(getId(pItem)))
	{
		return false; // Nothing to do with it
	}
	switch (_stateFilter)
	{
	case TO_WORK_ON:
		return grade==ExerciseReport::TO_WORK_ON || grade==ExerciseReport::ALMOST;
	case NOT_PLAYED:
		return grade==ExerciseReport::NOT_PLAYED;
	case DONE:
		return grade==ExerciseReport::DONE;
	case STUCK:
	case PLAY_AGAIN:
		{
			const auto it = _stats.find(getId(pItem));
			return it!=_stats.end() && (_stateFilter==STUCK ? it->second.bStuck : it->second.bPlayAgain);
		}
	default:
		return true;
	}
}

ExerciseTree::Selection ExerciseTree::getSelection() const
{
	Selection selection = {false, false, false, 0};
	for (QTreeWidgetItemIterator it(const_cast<ExerciseTree*>(this)); *it; ++it)
	{
		bool bSelected = false;
		for (const QTreeWidgetItem* p=*it; p; p=p->parent()) {bSelected = bSelected || p->isSelected();}
		if (!bSelected || isFolder(*it))
		{
			continue;
		}
		const auto result = _results.find(getId(*it));
		const bool bResult = result!=_results.end();
		selection.bNotDone = selection.bNotDone || !bResult || result->second.grade!=ExerciseReport::DONE;
		selection.bMarked = selection.bMarked || (bResult && result->second.bMarked);
		selection.bResult = selection.bResult || bResult;
		++selection.count;
	}
	return selection;
}

/// Undo and Redo are for the list here, and for the slots in the other parts of the window
bool ExerciseTree::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ShortcutOverride)
	{
		const QKeyEvent* pKey = static_cast<QKeyEvent*>(pEvent);
		if (pKey->matches(QKeySequence::Undo) || pKey->matches(QKeySequence::Redo) || pKey->keyCombination()==QKeyCombination(Qt::ControlModifier, Qt::Key_Y))
		{
			pEvent->accept();
			return true;
		}
	}
	return QTreeWidget::event(pEvent);
}

void ExerciseTree::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->matches(QKeySequence::Undo))
	{
		emit signalUndo();
	}
	else if (pEvent->matches(QKeySequence::Redo) || pEvent->keyCombination()==QKeyCombination(Qt::ControlModifier, Qt::Key_Y))
	{
		emit signalRedo();
	}
	else
	{
		QTreeWidget::keyPressEvent(pEvent);
	}
}

ExerciseTree::Totals ExerciseTree::updateFolder(QTreeWidgetItem* pFolder)
{
	Totals totals;
	const auto getTip = [](const QTreeWidgetItem* pItem, const QStringList& lines)
	{
		QStringList escaped;
		for (const QString& line : lines)
		{
			escaped << line.toHtmlEscaped();
		}
		return pItem->data(COLUMN_NAME, ROLE_TIP).toString()+(lines.isEmpty() ? QString() : QString("<p>%1</p>").arg(escaped.join("<br>")));
	};
	for (int i=0; i<pFolder->childCount(); ++i)
	{
		QTreeWidgetItem* pItem = pFolder->child(i);
		pItem->setTextAlignment(COLUMN_RESULT, Qt::AlignRight | Qt::AlignVCenter);
		if (isFolder(pItem))
		{
			const Totals counts = updateFolder(pItem);
			totals.count += counts.count;
			totals.doneCount += counts.doneCount;
			totals.attemptCount += counts.attemptCount;
			totals.seconds += counts.seconds;
			totals.days.insert(counts.days.begin(), counts.days.end());
			pItem->setData(COLUMN_NAME, ROLE_DONE, counts.count>0 ? double(counts.doneCount)/counts.count : 0);
			pItem->setText(COLUMN_RESULT, counts.count>0 ? QString("%1 / %2").arg(counts.doneCount).arg(counts.count) : QString());

			// What was played in the whole folder
			QStringList lines;
			if (counts.count>0)
			{
				lines << tr("Exercises done: %1 of %2").arg(counts.doneCount).arg(counts.count);
			}
			if (counts.attemptCount>0)
			{
				lines << tr("Attempts: %1, in %2").arg(QString::number(counts.attemptCount), ExerciseStats::getDurationText(counts.seconds));
				lines << tr("Days played: %1").arg(counts.days.size());
			}
			pItem->setToolTip(COLUMN_NAME, getTip(pItem, lines));
			continue;
		}
		const auto itStats = _stats.find(getId(pItem));
		if (itStats!=_stats.end())
		{
			totals.attemptCount += itStats->second.attemptCount;
			totals.seconds += itStats->second.seconds;
			totals.days.insert(itStats->second.days.begin(), itStats->second.days.end());
		}
		const auto it = _results.find(getId(pItem));
		const ExerciseReport::Grade grade = it==_results.end() ? ExerciseReport::NOT_PLAYED : it->second.grade;
		const bool bSkipped = isSkipped(getId(pItem));
		pItem->setData(COLUMN_NAME, ROLE_GRADE, int(grade));
		pItem->setText(COLUMN_RESULT, it==_results.end() ? QString() : it->second.text);
		pItem->setIcon(COLUMN_RESULT, grade==ExerciseReport::NOT_PLAYED ? QIcon() : QIcon(ExerciseReportView::createIcon(grade, ICON_SIZE, devicePixelRatioF())));
		pItem->setData(COLUMN_NAME, Qt::ForegroundRole, bSkipped ? QVariant(QBrush(palette().color(QPalette::Disabled, QPalette::Text))) : QVariant());
		pItem->setToolTip(COLUMN_NAME, getTip(pItem, itStats==_stats.end() ? QStringList() : itStats->second.lines)
			+(hasSound(getId(pItem)) ? QString("<p>%1</p>").arg(tr("Played with the music of its song")) : QString())+(bSkipped ? QString("<p>%1</p>").arg(_skipReason.toHtmlEscaped()) : QString()));
		if (bSkipped)
		{
			continue; // Not an exercise to do
		}
		++totals.count;
		totals.doneCount += grade==ExerciseReport::DONE ? 1 : 0;
	}
	return totals;
}

void ExerciseTree::showItem(QTreeWidgetItem* pItem)
{
	scrollToItem(pItem);
	for (QWidget* pParent=parentWidget(); pParent; pParent=pParent->parentWidget())
	{
		QScrollArea* pArea = qobject_cast<QScrollArea*>(pParent);
		if (pArea && pArea->widget() && isVisible())
		{
			const QRect rect = visualItemRect(pItem);
			const QPoint center = viewport()->mapTo(pArea->widget(), rect.center());
			pArea->ensureVisible(pArea->horizontalScrollBar()->value(), center.y(), 0, rect.height());
			return;
		}
	}
}

void ExerciseTree::setCurrentExercise(int id)
{
	const QSignalBlocker blocker(this);
	const bool bNew = id!=_current;
	_current = id;
	QTreeWidgetItem* pItem = findItem(id);
	if (pItem && pItem!=currentItem())
	{
		setCurrentItem(pItem);
		showItem(pItem);
	}
	else if (!pItem && bNew && currentItem() && !isFolder(currentItem()))
	{
		setCurrentItem(nullptr); // The user can choose it again
	}
	updateFonts();
}

void ExerciseTree::updateIcon(QTreeWidgetItem* pItem) const
{
	pItem->setIcon(0, Icons::get(isFolder(pItem) ? Icons::OPEN : _drawn.count(getId(pItem))>0 ? Icons::WAIT : hasSound(getId(pItem)) ? Icons::SONG : pItem->data(0, ROLE_PROVIDED).toBool() ? Icons::DRUM : Icons::TEMPLATE));
}

void ExerciseTree::setDrawnExercises(const std::set<int>& ids)
{
	const QSignalBlocker blocker(this);
	std::set<int> changedIds = _drawn;
	changedIds.insert(ids.begin(), ids.end());
	_drawn = ids;
	for (const int id : changedIds)
	{
		if (QTreeWidgetItem* pItem = findItem(id)) {updateIcon(pItem);}
	}
	viewport()->update();
}

void ExerciseTree::updateFonts()
{
	const QSignalBlocker blocker(this);
	for (QTreeWidgetItemIterator it(this); *it; ++it)
	{
		const bool bCurrent = _current!=ExerciseList::ROOT && getId(*it)==_current;
		if ((*it)->font(0).bold()!=bCurrent)
		{
			QFont newFont = font();
			newFont.setBold(bCurrent);
			(*it)->setFont(0, newFont);
		}
	}
}

void ExerciseTree::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (pEvent->source()==this)
	{
		QTreeWidget::dragEnterEvent(pEvent);
	}
	else if (!getFiles(pEvent->mimeData()).isEmpty())
	{
		pEvent->setDropAction(Qt::CopyAction); // The file is not moved
		pEvent->accept();
	}
	else
	{
		pEvent->ignore();
	}
}

void ExerciseTree::dragMoveEvent(QDragMoveEvent* pEvent)
{
	if (pEvent->source()==this)
	{
		QTreeWidget::dragMoveEvent(pEvent);
	}
	else
	{
		pEvent->setDropAction(Qt::CopyAction);
		pEvent->accept();
	}
}

void ExerciseTree::dropEvent(QDropEvent* pEvent)
{
	const bool bInside = pEvent->source()==this;
	QTreeWidgetItem* pItem = itemAt(pEvent->position().toPoint());
	QTreeWidgetItem* pFolder = pItem;
	int position = ExerciseList::END;
	const DropIndicatorPosition indicator = bInside ? dropIndicatorPosition() : OnItem; // Qt has no indicator for the files
	if (pItem && (indicator!=OnItem || !isFolder(pItem)))
	{
		pFolder = pItem->parent();
		position = (pFolder ? pFolder : invisibleRootItem())->indexOfChild(pItem)+(indicator==AboveItem ? 0 : 1);
	}

	const int folder = getFolderId(pFolder);
	const std::vector<int> ids = bInside ? getSelectedIds() : std::vector<int>();
	const QStringList paths = bInside ? QStringList() : getFiles(pEvent->mimeData());
	pEvent->setDropAction(Qt::CopyAction); // Qt must not remove the items: the owner changes the list
	pEvent->accept();
	stopAutoScroll();
	setState(NoState);
	viewport()->update();
	QTimer::singleShot(0, this, [this, ids, paths, folder, position]() // The other program waits for the end of this function
	{
		if (!ids.empty())
		{
			emit signalMoved(ids, folder, position);
		}
		else if (!paths.isEmpty())
		{
			emit signalFilesDropped(paths, folder, position);
		}
	});
}
