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

#include "GuideTarget.h"
#include "GraphSubWindow.h"
#include "Pad.h"
#include "ScoreView.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonArray>
#include <QtCore/QPersistentModelIndex>
#include <QtCore/QRegularExpression>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QAbstractItemView>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QTabBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QTreeView>

namespace GuideTarget
{
	const char* const OWN_PROPERTY = "guidePart";
}

namespace
{
	using namespace GuideTarget;

	const int MAX_ITEMS = 20000;	// Lines read in a list to find a text
	const int MAX_COLUMNS = 6;
	const int MISSING_TIME = 1000;	// ms before a line which was not found is looked for again
	const int MAX_LISTED = 250;		// Objects given to an assistant
	const int MAX_LISTED_ITEMS = 60;
	const int HIT_TOLERANCE = 40;	// ms, around the time of a point of the graph
	const QStringList KINDS({"panel", "object", "text", "item", "menu", "point", "area", "graph", "score"});

	bool isOwn(const QWidget* pWidget)
	{
		for (; pWidget; pWidget = pWidget->parentWidget())
		{
			if (pWidget->property(OWN_PROPERTY).toBool())
			{
				return true;
			}
		}
		return false;
	}

	/// Really on the screen: not in a hidden tab, not scrolled out
	/// On the screen: not in a panel which is behind another one
	bool isShown(const QWidget* pWidget)
	{
		if (!pWidget || !pWidget->isVisible())
		{
			return false;
		}
		if (!pWidget->visibleRegion().isEmpty())
		{
			return true;
		}
		// Nothing of its own is left when its children cover it, as the page of a score does with its view
		const QList<QWidget*> children = pWidget->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
		return std::any_of(children.begin(), children.end(), [](const QWidget* pChild) {return !pChild->isWindow() && !isOwn(pChild) && isShown(pChild);});
	}

	/// Windows in which a target is looked for: only the one that the user must answer, if there is one
	std::vector<QWidget*> getRoots(const Context& context)
	{
		QWidget* pModal = QApplication::activeModalWidget();
		if (pModal && !isOwn(pModal))
		{
			return {pModal};
		}
		std::vector<QWidget*> roots;
		if (context.pWindow)
		{
			roots.push_back(context.pWindow);
		}
		for (QWidget* pWidget : QApplication::topLevelWidgets())
		{
			const Qt::WindowType type = pWidget->windowType();
			if (pWidget!=context.pWindow && pWidget!=context.pCovered && pWidget->isVisible() && !isOwn(pWidget) && type!=Qt::Popup && type!=Qt::ToolTip)
			{
				roots.push_back(pWidget);
			}
		}
		return roots;
	}

	/// Shows the panel and the tabs which hide a widget
	void reveal(QWidget* pWidget)
	{
		for (QWidget* p = pWidget; p; p = p->parentWidget())
		{
			QStackedWidget* pStack = qobject_cast<QStackedWidget*>(p->parentWidget());
			if (QDockWidget* pDock = qobject_cast<QDockWidget*>(p))
			{
				pDock->show();
				pDock->raise();
			}
			else if (pStack && pStack->currentWidget()!=p)
			{
				if (QTabWidget* pTabs = qobject_cast<QTabWidget*>(pStack->parentWidget()))
				{
					pTabs->setCurrentWidget(p);
				}
			}
			else if (QScrollArea* pArea = qobject_cast<QScrollArea*>(p))
			{
				if (p!=pWidget)
				{
					pArea->ensureWidgetVisible(pWidget);
				}
			}
			if (p->isWindow())
			{
				break;
			}
		}
	}

	Place fail(const QString& error)
	{
		Place place;
		place.error = error;
		return place;
	}

	/// @param rect In the widget
	Place toPlace(QWidget* pWidget, const QRectF& rect, Shape shape)
	{
		Place place;
		place.pHost = pWidget->window();
		place.shape = shape;
		place.rects.push_back(QRectF(pWidget->mapTo(place.pHost.data(), rect.topLeft().toPoint()), rect.size()));
		return place;
	}

	QWidget* findObject(const Context& context, const QString& name)
	{
		QWidget* pHidden = nullptr;
		for (QWidget* pRoot : getRoots(context))
		{
			QList<QWidget*> widgets = pRoot->findChildren<QWidget*>(name);
			if (pRoot->objectName()==name)
			{
				widgets.prepend(pRoot);
			}
			for (QWidget* pWidget : widgets)
			{
				if (isOwn(pWidget))
				{
					continue;
				}
				if (isShown(pWidget))
				{
					return pWidget;
				}
				pHidden = pHidden ? pHidden : pWidget;
			}
		}
		return pHidden;
	}

	/// A panel by its name, the center, or any object
	QWidget* findContainer(const Context& context, const QString& name)
	{
		const auto it = context.panels.find(name);
		if (it!=context.panels.end())
		{
			return it->second;
		}
		return name=="center" ? context.pCenter : findObject(context, name);
	}

	struct Match
	{
		QWidget*	pWidget;
		QRect		rect;	///< In the widget
		int			tab = -1;	///< If it is a tab: its rect can be under the arrows of its bar
	};

	/// Where the tabs of a bar are visible: its arrows are over the tabs when it is too narrow
	QRect getTabArea(const QTabBar* pTabs)
	{
		static const QRegularExpression ARROWS("^Scroll(Left|Right)Button$"); // Names of Qt
		QRect area = pTabs->rect();
		for (const QToolButton* pArrow : pTabs->findChildren<QToolButton*>(ARROWS, Qt::FindDirectChildrenOnly))
		{
			if (!pArrow->isHidden())
			{
				const QRect arrow = pArrow->geometry();
				arrow.center().x()>pTabs->rect().center().x() ? area.setRight(std::min(area.right(), arrow.left()-1)) : area.setLeft(std::max(area.left(), arrow.right()+1));
			}
		}
		return area;
	}

	/// Moves the tabs as the user does, with the arrows
	void showTab(const QTabBar* pTabs, int tab)
	{
		const auto isOutside = [pTabs, tab](bool bRight)
		{
			const QRect rect = pTabs->tabRect(tab);
			const QRect area = getTabArea(pTabs);
			return bRight ? rect.right()>area.right() : rect.left()<area.left();
		};
		const bool bRight = isOutside(true);
		QToolButton* pArrow = pTabs->findChild<QToolButton*>(bRight ? "ScrollRightButton" : "ScrollLeftButton", Qt::FindDirectChildrenOnly);
		for (int i=0; pArrow && !pArrow->isHidden() && i<pTabs->count() && isOutside(bRight); ++i)
		{
			pArrow->click();
		}
	}

	void findText(QWidget* pRoot, const QString& wanted, std::vector<Match>& rMatches)
	{
		QList<QWidget*> widgets = pRoot->findChildren<QWidget*>();
		widgets.prepend(pRoot);
		for (QWidget* pWidget : widgets)
		{
			if (const QTabBar* pTabs = qobject_cast<const QTabBar*>(pWidget))
			{
				for (int i=0; i<pTabs->count(); ++i)
				{
					if (pTabs->isTabVisible(i) && simplify(pTabs->tabText(i))==wanted)
					{
						rMatches.push_back({pWidget, pTabs->tabRect(i), i});
					}
				}
			}
			else if (const QMenuBar* pBar = qobject_cast<const QMenuBar*>(pWidget))
			{
				for (QAction* pAction : pBar->actions())
				{
					if (pAction->isVisible() && simplify(pAction->text())==wanted)
					{
						rMatches.push_back({pWidget, pBar->actionGeometry(pAction)});
					}
				}
			}
			else
			{
				const QAbstractButton* pButton = qobject_cast<const QAbstractButton*>(pWidget);
				const QLabel* pLabel = qobject_cast<const QLabel*>(pWidget);
				const QGroupBox* pBox = qobject_cast<const QGroupBox*>(pWidget);
				const QLineEdit* pEdit = qobject_cast<const QLineEdit*>(pWidget);
				const QString text = pButton ? pButton->text() : pLabel ? pLabel->text() : pBox ? pBox->title() : pEdit ? pEdit->placeholderText() : QString();
				if (!text.isEmpty() && simplify(text)==wanted)
				{
					rMatches.push_back({pWidget, pWidget->rect()});
				}
			}
		}
		rMatches.erase(std::remove_if(rMatches.begin(), rMatches.end(), [](const Match& match) {return isOwn(match.pWidget);}), rMatches.end());
	}

	bool findItem(const QAbstractItemModel* pModel, const QModelIndex& parent, const QString& wanted, int& rBudget, QModelIndex& rFound)
	{
		const int rows = pModel->rowCount(parent);
		const int columns = qMin(pModel->columnCount(parent), MAX_COLUMNS);
		for (int row=0; row<rows; ++row)
		{
			for (int column=0; column<columns; ++column)
			{
				const QModelIndex index = pModel->index(row, column, parent);
				if (--rBudget<0)
				{
					return false;
				}
				if (simplify(index.data().toString())==wanted)
				{
					rFound = index;
					return true;
				}
			}
			const QModelIndex child = pModel->index(row, 0, parent);
			if (pModel->hasChildren(child) && findItem(pModel, child, wanted, rBudget, rFound))
			{
				return true;
			}
		}
		return false;
	}

	/// The groups of a tree can be shared between several ones, as in Pad Settings in a wide tab: each one hides the lines of the other ones
	bool isLineHidden(const QAbstractItemView* pView, const QModelIndex& index)
	{
		const QTreeView* pTree = qobject_cast<const QTreeView*>(pView);
		for (QModelIndex line = index; pTree && line.isValid(); line = line.parent())
		{
			if (pTree->isRowHidden(line.row(), line.parent()))
			{
				return true;
			}
		}
		return false;
	}

	/// The whole line, in the viewport
	QRect getItemRect(const QAbstractItemView* pView, const QModelIndex& index)
	{
		QRect rect;
		for (int column=0; column<pView->model()->columnCount(index.parent()); ++column)
		{
			rect |= pView->visualRect(index.sibling(index.row(), column));
		}
		return rect & pView->viewport()->rect();
	}

	/// Last line found: a guide asks for the same one at each of its checks, it is not looked for in the whole list each time
	struct KnownItem
	{
		QString							wanted;
		QString							in;
		QPointer<QAbstractItemView>		pView;			///< Null if the line was not found
		QPersistentModelIndex			index;
		QElapsedTimer					clock;			///< Since the search
	};
	KnownItem knownItem;

	Place findItemPlace(const Context& context, const QString& text, const QString& in, bool bReveal)
	{
		const QString wanted = simplify(text);
		if (!bReveal && knownItem.wanted==wanted && knownItem.in==in && isShown(knownItem.pView) && knownItem.index.isValid() && knownItem.index.model()==knownItem.pView->model() && simplify(knownItem.index.data().toString())==wanted)
		{
			const QRect rect = getItemRect(knownItem.pView, knownItem.index);
			if (!rect.isEmpty())
			{
				return toPlace(knownItem.pView->viewport(), rect, FRAME);
			}
		}
		const QString missing = QString("No line of a list has the text \"%1\".").arg(text);
		if (!bReveal && knownItem.wanted==wanted && knownItem.in==in && !knownItem.pView && knownItem.clock.isValid() && knownItem.clock.elapsed()<MISSING_TIME)
		{
			return fail(missing); // A long list is not read several times in a second for a line that it has not
		}
		QList<QAbstractItemView*> views;
		if (in.isEmpty())
		{
			for (QWidget* pRoot : getRoots(context))
			{
				views += pRoot->findChildren<QAbstractItemView*>();
			}
		}
		else if (QWidget* pContainer = findContainer(context, in))
		{
			views = pContainer->findChildren<QAbstractItemView*>();
			if (QAbstractItemView* pView = qobject_cast<QAbstractItemView*>(pContainer))
			{
				views.prepend(pView);
			}
		}
		else
		{
			return fail(QString("\"%1\" is not a panel nor an object: see list_guide_targets.").arg(in));
		}
		std::stable_sort(views.begin(), views.end(), [](const QAbstractItemView* pLeft, const QAbstractItemView* pRight) {return isShown(pLeft) && !isShown(pRight);});
		// The lines read are counted for each search in all the lists
		const auto findIn = [&wanted](QAbstractItemView* pView, int& rBudget, QModelIndex& rIndex)
		{
			const QWidget* pParent = pView->parentWidget();
			const bool bChoices = pParent && qobject_cast<const QComboBox*>(pParent->parentWidget());
			return !isOwn(pView) && pView->model() && !bChoices && findItem(pView->model(), pView->rootIndex(), wanted, rBudget, rIndex);
		};
		const auto findInAll = [&views, &findIn]()
		{
			int budget = MAX_ITEMS;
			QModelIndex unused;
			return std::any_of(views.begin(), views.end(), [&](QAbstractItemView* pView) {return findIn(pView, budget, unused);});
		};
		if (bReveal && !in.isEmpty() && !findInAll())
		{
			// The tabs of a panel can choose what its list shows, as in Pad Settings: the line is looked for behind each one
			QWidget* pContainer = findContainer(context, in);
			for (QTabBar* pBar : pContainer->findChildren<QTabBar*>())
			{
				const int current = pBar->currentIndex();
				bool bFound = qobject_cast<QTabWidget*>(pBar->parentWidget())!=nullptr; // Its pages are widgets, shown by reveal()
				for (int tab = 0; tab<pBar->count() && !bFound; ++tab)
				{
					pBar->setCurrentIndex(tab);
					bFound = findInAll();
				}
				if (!bFound)
				{
					pBar->setCurrentIndex(current);
				}
			}
		}
		const QString notVisible = QString("The line \"%1\" is not on the screen.").arg(text);
		bool bHidden = false;
		int budget = MAX_ITEMS;
		for (QAbstractItemView* pView : views)
		{
			QModelIndex index;
			if (!findIn(pView, budget, index))
			{
				continue;
			}
			if (isLineHidden(pView, index))
			{
				bHidden = true;
				continue;
			}
			knownItem = {wanted, in, pView, index, QElapsedTimer()};
			if (bReveal)
			{
				reveal(pView);
				if (QTreeView* pTree = qobject_cast<QTreeView*>(pView))
				{
					for (QModelIndex parent = index.parent(); parent.isValid(); parent = parent.parent())
					{
						pTree->expand(parent);
					}
				}
				if (getItemRect(pView, index).height()<pView->visualRect(index).height() || getItemRect(pView, index).isEmpty())
				{
					pView->scrollTo(index);
				}
			}
			const QRect rect = getItemRect(pView, index);
			if (isShown(pView) && !rect.isEmpty())
			{
				return toPlace(pView->viewport(), rect, FRAME);
			}
			return fail(notVisible);
		}
		knownItem = {wanted, in, nullptr, QPersistentModelIndex(), QElapsedTimer()};
		if (bHidden)
		{
			return fail(notVisible);
		}
		knownItem.clock.start();
		return fail(missing);
	}

	Place findMenuPlace(const Context& context, const QStringList& path)
	{
		QList<QMenu*> menus;
		for (QWidget* pWidget : QApplication::topLevelWidgets())
		{
			QMenu* pMenu = qobject_cast<QMenu*>(pWidget);
			if (pMenu && pMenu->isVisible() && !isOwn(pMenu))
			{
				menus << pMenu;
			}
		}
		// The deepest part of the path which is on the screen: the action if its menu is open, or else the menu to open
		for (int i=int(path.size())-1; i>=0; --i)
		{
			const QString wanted = simplify(path[i]);
			for (QMenu* pMenu : menus)
			{
				for (QAction* pAction : pMenu->actions())
				{
					if (pAction->isVisible() && !pAction->isSeparator() && simplify(pAction->text())==wanted)
					{
						Place place = toPlace(pMenu, pMenu->actionGeometry(pAction), FRAME);
						place.bOnTheWay = i+1<path.size();
						return place;
					}
				}
			}
		}
		for (QWidget* pRoot : getRoots(context))
		{
			for (QMenuBar* pBar : pRoot->findChildren<QMenuBar*>())
			{
				for (QAction* pAction : pBar->actions())
				{
					if (isShown(pBar) && pAction->isVisible() && simplify(pAction->text())==simplify(path[0]))
					{
						Place place = toPlace(pBar, pBar->actionGeometry(pAction), FRAME);
						place.bOnTheWay = path.size()>1;
						return place;
					}
				}
			}
		}
		return fail(QString("No open menu has \"%1\".").arg(path.join(" > ")));
	}

	QString compact(const QString& name)
	{
		return name.toLower().remove(' ').remove('-').remove('_');
	}

	/// The hi-hat has also the curves of its open positions
	std::vector<int> findPads(const QString& name)
	{
		std::vector<int> types;
		for (int type=0; type<Pad::TYPE_COUNT; ++type)
		{
			if (compact(Pad::getName(Pad::Type(type)))==compact(name))
			{
				types.push_back(type);
				if (type==Pad::HIHAT)
				{
					types.push_back(Pad::OPEN_HIHAT);
					types.push_back(Pad::SIZZLE_HIHAT);
				}
			}
		}
		return types;
	}

	Place findGraphPlace(const Context& context, const QJsonObject& graph, bool bReveal)
	{
		GraphSubWindow* pGraph = context.pGraph;
		if (!pGraph)
		{
			return fail("There is no graph.");
		}
		if (!isShown(pGraph) && bReveal && context.showCenter)
		{
			context.showCenter(false);
		}
		if (!isShown(pGraph))
		{
			return fail("The graph is not displayed.");
		}
		if (graph.contains("points"))
		{
			Place place;
			for (const QJsonValue& point : graph["points"].toArray())
			{
				QPointF position;
				if (pGraph->getHitPosition(findPads(point["pad"].toString()), point["time_ms"].toInt(), HIT_TOLERANCE, position))
				{
					const Place one = toPlace(pGraph, QRectF(position-QPointF(4, 4), QSizeF(8, 8)), RINGS);
					place.pHost = one.pHost;
					place.shape = RINGS;
					place.rects.push_back(one.rects[0]);
				}
			}
			return place.isFound() ? place : fail("None of these points is displayed in the graph: show their time with show_view (from_ms, to_ms), and give the time of a hit of the pad.");
		}
		std::vector<int> pads;
		for (const QJsonValue& pad : graph["pads"].toArray())
		{
			const std::vector<int> types = findPads(pad.toString());
			pads.insert(pads.end(), types.begin(), types.end());
		}
		const int begin = graph["from_ms"].toInt();
		const int end = graph["to_ms"].toInt();
		QRectF rect = pGraph->getZoneRect(begin, end, pads);
		if (rect.isEmpty() && bReveal)
		{
			const int margin = qMax(1000, end-begin);
			pGraph->showZone(qMax(0, begin-margin), end+margin);
			rect = pGraph->getZoneRect(begin, end, pads);
		}
		return rect.isEmpty() ? fail("This part of the graph is not displayed.") : toPlace(pGraph, rect, pads.empty() ? ZONE : FRAME);
	}

	Place findScorePlace(const Context& context, const QJsonObject& score, bool bReveal)
	{
		ScoreView* pScore = context.pScore;
		if (!pScore)
		{
			return fail("There is no score.");
		}
		if (!isShown(pScore) && bReveal && context.showCenter)
		{
			context.showCenter(true);
		}
		if (!isShown(pScore))
		{
			return fail("The score is not displayed.");
		}
		QWidget* pViewport = pScore->viewport();
		const QRectF visible = pViewport->rect();
		std::vector<QRectF> rects;
		const bool bBars = score.contains("from_bar");
		if (bBars)
		{
			const int first = score["from_bar"].toInt()-context.firstBar;
			const int last = score["to_bar"].toInt(score["from_bar"].toInt())-context.firstBar;
			if (bReveal && !visible.contains(pScore->getBarRect(first)))
			{
				pScore->showBar(first);
			}
			for (int bar=first; bar<=last && bar-first<1000; ++bar)
			{
				rects.push_back(pScore->getBarRect(bar));
			}
		}
		else
		{
			QJsonArray notes = score["notes"].toArray();
			for (int note=score["from_note"].toInt(); !score.contains("notes") && note<=score["to_note"].toInt(score["from_note"].toInt()) && notes.size()<1000; ++note)
			{
				notes.append(note);
			}
			for (const QJsonValue& note : notes)
			{
				rects.push_back(pScore->getNoteRect(note.toInt(-1)));
			}
			const QRectF first = rects.empty() ? QRectF() : rects[0];
			if (bReveal && !first.isEmpty() && !visible.contains(first))
			{
				QScrollBar* pBar = pScore->verticalScrollBar();
				pBar->setValue(pBar->value()+int(first.center().y()-visible.height()/3));
				for (int i=0; i<notes.size(); ++i)
				{
					rects[i] = pScore->getNoteRect(notes[i].toInt(-1));
				}
			}
		}
		rects.erase(std::remove_if(rects.begin(), rects.end(), [&visible](const QRectF& rect) {return rect.isEmpty() || !visible.intersects(rect);}), rects.end());
		if (rects.empty())
		{
			return fail(bBars ? "These bars are not displayed in the score." : "These notes are not displayed in the score.");
		}
		Place place;
		place.bPaper = true;
		const bool bRings = score.contains("notes");
		QRectF bounds;
		for (const QRectF& rect : rects)
		{
			const Place one = toPlace(pViewport, rect, bRings ? RINGS : FRAME);
			place.pHost = one.pHost;
			place.shape = one.shape;
			bounds |= one.rects[0];
			if (bRings)
			{
				place.rects.push_back(one.rects[0]);
			}
		}
		if (!bRings)
		{
			// One frame for each line of the score: bars at the end of a line and at the beginning of the next one are not a block
			for (const QRectF& rect : rects)
			{
				const QRectF one = toPlace(pViewport, rect, FRAME).rects[0];
				const bool bSameLine = !place.rects.empty() && one.center().y()>place.rects.back().top() && one.center().y()<place.rects.back().bottom();
				if (bSameLine)
				{
					place.rects.back() |= one;
				}
				else
				{
					place.rects.push_back(one);
				}
			}
			place.shape = place.rects.size()>1 ? FRAMES : FRAME;
		}
		return place;
	}

	bool isFraction(const QJsonValue& value)
	{
		return value.isDouble() && value.toDouble()>=0 && value.toDouble()<=1;
	}

	QString getKind(const QJsonObject& target)
	{
		QString kind;
		for (const QString& key : KINDS)
		{
			if (target.contains(key))
			{
				kind = kind.isEmpty() ? key : QString("?");
			}
		}
		return kind;
	}

	QString getClassName(const QWidget* pWidget)
	{
		if (qobject_cast<const QAbstractButton*>(pWidget))
		{
			return pWidget->inherits("QCheckBox") || pWidget->inherits("ToggleSwitch") ? "check box" : pWidget->inherits("QRadioButton") ? "choice" : "button";
		}
		return qobject_cast<const QLineEdit*>(pWidget) ? "field" : qobject_cast<const QComboBox*>(pWidget) ? "list of choices" : qobject_cast<const QAbstractItemView*>(pWidget) ? "list"
			: qobject_cast<const QGroupBox*>(pWidget) ? "box" : qobject_cast<const QLabel*>(pWidget) ? "text" : pWidget->inherits("QAbstractSpinBox") ? "number" : QString();
	}

	void listItems(const QAbstractItemView* pView, const QModelIndex& parent, const QString& prefix, QJsonArray& rItems)
	{
		const QAbstractItemModel* pModel = pView->model();
		for (int row=0; pModel && row<pModel->rowCount(parent) && rItems.size()<MAX_LISTED_ITEMS; ++row)
		{
			const QModelIndex index = pModel->index(row, 0, parent);
			if (isLineHidden(pView, index))
			{
				continue;
			}
			const QString text = index.data().toString().simplified();
			if (!text.isEmpty())
			{
				rItems.append(prefix+text);
			}
			if (pModel->hasChildren(index))
			{
				listItems(pView, index, prefix+"  ", rItems);
			}
		}
	}
}

static GuideTarget::Place findPlace(const GuideTarget::Context& context, const QJsonObject& target, bool bReveal);

QRectF GuideTarget::Place::getBounds() const
{
	QRectF bounds;
	for (const QRectF& rect : rects)
	{
		bounds = bounds.isNull() ? rect : bounds.united(rect);
	}
	return bounds;
}

QString GuideTarget::simplify(const QString& text)
{
	static const QRegularExpression tags("<[^>]*>");
	QString result = text.section('\t', 0, 0);
	if (result.contains('<'))
	{
		result.remove(tags);
	}
	result.replace("&&", QString(QChar(1)));
	result.remove('&');
	result.replace(QChar(1), '&');
	result = result.simplified();
	while (result.endsWith('.') || result.endsWith(':') || result.endsWith(QChar(0x2026)))
	{
		result.chop(1);
	}
	return result.simplified().toLower();
}

QString GuideTarget::check(const QJsonObject& target)
{
	const QString kind = getKind(target);
	if (target.isEmpty())
	{
		return QString(); // A bubble without target
	}
	if (kind.isEmpty() || kind=="?")
	{
		return QString("A target has one of these keys: %1.").arg(KINDS.join(", "));
	}
	const QJsonValue value = target[kind];
	if (target.contains("in") && !target["in"].isString())
	{
		return "\"in\" is the name of a panel or of an object.";
	}
	if (kind=="menu")
	{
		const QJsonArray path = value.toArray();
		const bool bTexts = std::all_of(path.begin(), path.end(), [](const QJsonValue& part) {return part.isString() && !part.toString().isEmpty();});
		return !path.isEmpty() && bTexts ? QString() : QString("\"menu\" is the list of the texts to click on, for example [\"File\", \"Export Everything\"].");
	}
	if (kind=="point" || kind=="area")
	{
		const QJsonArray numbers = value.toArray();
		const bool bFractions = std::all_of(numbers.begin(), numbers.end(), isFraction);
		const int count = kind=="point" ? 2 : 4;
		return numbers.size()==count && bFractions ? QString() : QString("\"%1\" has %2 numbers from 0 to 1: fractions of the width and of the height of \"in\", or of the window.").arg(kind).arg(count);
	}
	if (kind=="graph")
	{
		const QJsonObject graph = value.toObject();
		if (graph.contains("points"))
		{
			const QJsonArray points = graph["points"].toArray();
			const bool bPoints = std::all_of(points.begin(), points.end(), [](const QJsonValue& point) {return point["time_ms"].isDouble() && !findPads(point["pad"].toString()).empty();});
			return !points.isEmpty() && bPoints ? QString() : QString("Each point of \"graph\" has time_ms and pad, the name of a pad.");
		}
		for (const QJsonValue& pad : graph["pads"].toArray())
		{
			if (findPads(pad.toString()).empty())
			{
				return QString("\"%1\" is not a pad.").arg(pad.toString());
			}
		}
		return graph["from_ms"].isDouble() && graph["to_ms"].isDouble() && graph["to_ms"].toInt()>graph["from_ms"].toInt() ? QString() : QString("\"graph\" has from_ms and to_ms, or points.");
	}
	if (kind=="score")
	{
		const QJsonObject score = value.toObject();
		const int count = int(score.contains("notes"))+int(score.contains("from_note"))+int(score.contains("from_bar"));
		return count==1 ? QString() : QString("\"score\" has notes, or from_note and to_note, or from_bar and to_bar.");
	}
	return value.isString() && !value.toString().isEmpty() ? QString() : QString("\"%1\" must be a text.").arg(kind);
}

QWidget* GuideTarget::getActiveWindow(const Context& context)
{
	QWidget* pModal = QApplication::activeModalWidget();
	return pModal && !isOwn(pModal) ? pModal : context.pWindow;
}

GuideTarget::Place GuideTarget::find(const Context& context, const QJsonObject& target, bool bReveal)
{
	const Place place = findPlace(context, target, bReveal);
	// A panel is always the one of the main window
	const bool bCovered = place.isFound() && context.pCovered && place.pHost==context.pCovered;
	return bCovered ? fail("It is in the main window, which is behind the score on the full screen.") : place;
}

static GuideTarget::Place findPlace(const GuideTarget::Context& context, const QJsonObject& target, bool bReveal)
{
	using namespace GuideTarget;
	const QString kind = getKind(target);
	const QString in = target["in"].toString();
	const QString name = target[kind].toString();
	if (kind=="panel")
	{
		QWidget* pPanel = findContainer(context, name);
		if (!pPanel || (context.panels.count(name)==0 && name!="center"))
		{
			return fail(QString("\"%1\" is not a panel.").arg(name));
		}
		if (bReveal && !isShown(pPanel))
		{
			reveal(pPanel);
		}
		return isShown(pPanel) ? toPlace(pPanel, pPanel->rect(), PANEL) : fail(QString("The panel \"%1\" is not displayed.").arg(name));
	}
	if (kind=="object")
	{
		QWidget* pObject = findObject(context, name);
		if (pObject && bReveal && !isShown(pObject))
		{
			reveal(pObject);
		}
		if (!isShown(pObject))
		{
			return fail(pObject ? QString("\"%1\" is not on the screen.").arg(name) : QString("No object has the name \"%1\": see list_guide_targets.").arg(name));
		}
		return toPlace(pObject, pObject->rect(), qobject_cast<QDockWidget*>(pObject) ? PANEL : FRAME);
	}
	if (kind=="text")
	{
		std::vector<Match> matches;
		QWidget* pContainer = in.isEmpty() ? nullptr : findContainer(context, in);
		if (!in.isEmpty() && !pContainer)
		{
			return fail(QString("\"%1\" is not a panel nor an object: see list_guide_targets.").arg(in));
		}
		for (QWidget* pRoot : pContainer ? std::vector<QWidget*>{pContainer} : getRoots(context))
		{
			findText(pRoot, simplify(name), matches);
		}
		// First the ones which are on the screen
		std::stable_partition(matches.begin(), matches.end(), [](const Match& match) {return isShown(match.pWidget);});
		for (const Match& match : matches)
		{
			QRect rect = match.rect;
			if (bReveal && !isShown(match.pWidget))
			{
				reveal(match.pWidget);
				std::vector<Match> again; // Its size can change when it is shown
				findText(match.pWidget, simplify(name), again);
				rect = again.empty() ? rect : again[0].rect;
			}
			if (!isShown(match.pWidget))
			{
				continue;
			}
			if (const QTabBar* pTabs = match.tab>=0 ? qobject_cast<const QTabBar*>(match.pWidget) : nullptr)
			{
				if (bReveal)
				{
					showTab(pTabs, match.tab);
				}
				rect = pTabs->tabRect(match.tab); // First: it places the arrows
				rect &= getTabArea(pTabs);
			}
			if (!rect.isEmpty())
			{
				return toPlace(match.pWidget, rect, FRAME);
			}
		}
		return fail(matches.empty() ? QString("Nothing has the text \"%1\" in the window.").arg(name) : QString("\"%1\" is not on the screen.").arg(name));
	}
	if (kind=="item")
	{
		return findItemPlace(context, name, in, bReveal);
	}
	if (kind=="menu")
	{
		QStringList path;
		for (const QJsonValue& part : target[kind].toArray())
		{
			path << part.toString();
		}
		return findMenuPlace(context, path);
	}
	if (kind=="point" || kind=="area")
	{
		QWidget* pContainer = in.isEmpty() ? getActiveWindow(context) : findContainer(context, in);
		if (pContainer && bReveal && !isShown(pContainer))
		{
			reveal(pContainer);
		}
		if (!isShown(pContainer))
		{
			return fail(pContainer ? QString("\"%1\" is not on the screen.").arg(in) : QString("\"%1\" is not a panel nor an object: see list_guide_targets.").arg(in));
		}
		const QJsonArray numbers = target[kind].toArray();
		const QSizeF size = pContainer->size();
		const QPointF corner(numbers[0].toDouble()*size.width(), numbers[1].toDouble()*size.height());
		return kind=="point" ? toPlace(pContainer, QRectF(corner, QSizeF(0, 0)), POINT)
			: toPlace(pContainer, QRectF(corner, QSizeF(numbers[2].toDouble()*size.width(), numbers[3].toDouble()*size.height())) & QRectF(pContainer->rect()), FRAME);
	}
	if (kind=="graph")
	{
		return findGraphPlace(context, target[kind].toObject(), bReveal);
	}
	if (kind=="score")
	{
		return findScorePlace(context, target[kind].toObject(), bReveal);
	}
	return fail(QString());
}

QJsonObject GuideTarget::list(const Context& context, const QString& in)
{
	QJsonObject result;
	QWidget* pActive = getActiveWindow(context);
	QWidget* pContainer = in.isEmpty() ? pActive : findContainer(context, in);
	if (!pContainer)
	{
		return result;
	}
	result["window"] = pActive ? pActive->windowTitle() : QString();
	result["modal"] = pActive!=context.pWindow;

	QJsonArray panels;
	for (const auto& panel : context.panels)
	{
		panels.append(QJsonObject{{"panel", panel.first}, {"title", panel.second->windowTitle()}, {"displayed", isShown(panel.second)}});
	}
	if (pActive==context.pWindow && in.isEmpty())
	{
		result["panels"] = panels;
	}

	// What is on the screen, and what a tab hides: a guide can show it
	QJsonArray objects;
	QList<QWidget*> widgets = pContainer->findChildren<QWidget*>();
	for (const QWidget* pWidget : widgets)
	{
		if (objects.size()>=MAX_LISTED)
		{
			result["cut"] = true;
			break;
		}
		const bool bShown = isShown(pWidget);
		if (isOwn(pWidget) || pWidget->isHidden() && !qobject_cast<QStackedWidget*>(pWidget->parentWidget()) || (!bShown && in.isEmpty()))
		{
			continue;
		}
		if (const QTabBar* pTabs = qobject_cast<const QTabBar*>(pWidget))
		{
			for (int i=0; i<pTabs->count(); ++i)
			{
				if (pTabs->isTabVisible(i))
				{
					objects.append(QJsonObject{{"text", pTabs->tabText(i)}, {"kind", "tab"}});
				}
			}
			continue;
		}
		const QString kind = getClassName(pWidget);
		const QAbstractButton* pButton = qobject_cast<const QAbstractButton*>(pWidget);
		const QLabel* pLabel = qobject_cast<const QLabel*>(pWidget);
		const QGroupBox* pBox = qobject_cast<const QGroupBox*>(pWidget);
		const QString text = pButton ? pButton->text() : pBox ? pBox->title() : pLabel && !in.isEmpty() ? pLabel->text() : QString();
		const QString name = pWidget->objectName().startsWith("qt_") ? QString() : pWidget->objectName();
		if (kind.isEmpty() || (text.isEmpty() && name.isEmpty()) || (pLabel && text.isEmpty()))
		{
			continue;
		}
		QJsonObject object{{"kind", kind}};
		if (!text.isEmpty())
		{
			object["text"] = text.left(80);
		}
		if (!name.isEmpty())
		{
			object["object"] = name;
		}
		if (!bShown)
		{
			object["displayed"] = false;
		}
		const QAbstractItemView* pView = qobject_cast<const QAbstractItemView*>(pWidget);
		if (pView && !in.isEmpty())
		{
			QJsonArray items;
			listItems(pView, pView->rootIndex(), QString(), items);
			object["items"] = items;
		}
		objects.append(object);
	}
	result["objects"] = objects;

	QJsonArray menus;
	for (const QMenuBar* pBar : pContainer->findChildren<QMenuBar*>())
	{
		for (const QAction* pAction : pBar->actions())
		{
			QJsonArray actions;
			for (const QAction* pChild : pAction->menu() ? pAction->menu()->actions() : QList<QAction*>())
			{
				if (pChild->isVisible() && !pChild->isSeparator())
				{
					actions.append(pChild->text().section('\t', 0, 0).remove('&'));
				}
			}
			menus.append(QJsonObject{{"menu", pAction->text().remove('&')}, {"actions", actions}});
		}
	}
	if (!menus.isEmpty())
	{
		result["menus"] = menus;
	}
	QJsonArray open;
	for (QWidget* pWidget : QApplication::topLevelWidgets())
	{
		const QMenu* pMenu = qobject_cast<const QMenu*>(pWidget);
		for (const QAction* pAction : pMenu && pMenu->isVisible() ? pMenu->actions() : QList<QAction*>())
		{
			if (pAction->isVisible() && !pAction->isSeparator())
			{
				open.append(pAction->text().section('\t', 0, 0).remove('&'));
			}
		}
	}
	if (!open.isEmpty())
	{
		result["open_menu"] = open;
	}
	return result;
}
