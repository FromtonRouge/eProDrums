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
#include "Test.h"
#include "ColumnFlow.h"
#include "TabShape.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QRandomGenerator>
#include <QtCore/QTimer>
#include <QtWidgets/QBoxLayout>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QScrollBar>

#include <algorithm>
#include <memory>
#include <set>

namespace
{
	/// A tab which scrolls, with blocks of a known height
	struct Tab
	{
		Tab()
		{
			area.setWidgetResizable(true);
			area.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
			pContent = new QWidget;
			pFlow = new ColumnFlow(pContent);
			area.setWidget(pContent);
			area.resize(400, 800);
		}

		QWidget* add(int height, bool bTitle=false)
		{
			QWidget* pWidget = new QWidget(pContent);
			pWidget->setFixedHeight(height);
			pFlow->addBreak(bTitle);
			pFlow->getLayout()->addWidget(pWidget);
			blocks.push_back(pWidget);
			titles.push_back(bTitle);
			return pWidget;
		}

		void end()
		{
			pFlow->getLayout()->addStretch(1);
			area.show();
			wait();
		}

		void resize(int width, int height)
		{
			area.resize(width, height);
			wait();
		}

		static void wait()
		{
			for (int i=0; i<4; ++i)
			{
				QCoreApplication::sendPostedEvents();
				QCoreApplication::processEvents();
			}
		}

		/// Every block is visible, in the order of reading, in columns which have the same width and begin at the same height
		void check()
		{
			std::vector<int> tops;
			std::set<int> widths;
			const QWidget* pLast = nullptr;
			for (size_t i=0; i<blocks.size(); ++i)
			{
				if (blocks[i]->isHidden())
				{
					continue;
				}
				const QRect rect = blocks[i]->geometry();
				CHECK(pContent->rect().contains(rect));
				widths.insert(rect.width());
				if (!pLast || rect.left()>pLast->geometry().right())
				{
					tops.push_back(rect.top());
				}
				else
				{
					CHECK(rect.left()==pLast->x() && rect.top()>pLast->geometry().bottom());
				}
				if (titles[i])
				{
					CHECK(blocks[i+1]->isHidden() || blocks[i+1]->x()==rect.x());
				}
				pLast = blocks[i];
			}
			CHECK_EQUAL(std::max(1, int(tops.size())), pFlow->getColumnCount());
			CHECK(std::all_of(tops.begin(), tops.end(), [&tops](int top) {return top==tops[0];}));
			CHECK(widths.empty() || *widths.rbegin()-*widths.begin()<=1);
			CHECK(pContent->width()<=area.viewport()->width()); // Nothing is cut on the right
		}

		QScrollArea				area;
		QWidget*				pContent;
		ColumnFlow*				pFlow;
		std::vector<QWidget*>	blocks;
		std::vector<bool>		titles;
	};
}

TEST(columns, "the content of a wide tab is in several columns")
{
	Tab tab;
	for (int i=0; i<6; ++i)
	{
		tab.add(100);
	}
	tab.end();
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 1);
	tab.check();
	std::vector<QRect> places;
	for (const QWidget* p : tab.blocks) {places.push_back(p->geometry());}

	// Two blocks in each of the three columns
	tab.resize(1250, 300);
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 3);
	tab.check();
	for (size_t i=0; i<6; i+=2)
	{
		CHECK(tab.blocks[i]->x()==tab.blocks[i+1]->x() && tab.blocks[i]->y()==tab.blocks[0]->y());
	}
	tab.resize(700, 300);
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 2);
	tab.check();
	CHECK(tab.blocks[2]->x()==tab.blocks[0]->x() && tab.blocks[3]->x()>tab.blocks[2]->x());

	// Not wide enough, or higher than wide
	for (const QSize& size : {QSize(690, 300), QSize(1000, 1200), QSize(400, 800)})
	{
		tab.resize(size.width(), size.height());
		CHECK_EQUAL(tab.pFlow->getColumnCount(), 1);
		tab.check();
	}
	for (size_t i=0; i<places.size(); ++i)
	{
		CHECK(tab.blocks[i]->geometry()==places[i]); // As before
	}
	CHECK_EQUAL(tab.pFlow->getLayout()->count(), 7); // With the stretch
}

TEST(columns, "a title stays with what is below it, and a hidden block has no place")
{
	Tab tab;
	tab.add(200);
	tab.add(20, true);
	tab.add(180);
	QWidget* pHidden = tab.add(300);
	pHidden->hide();
	tab.add(200);
	tab.end();
	tab.resize(700, 300);
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 2);
	tab.check();
	tab.resize(1250, 300);
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 3);
	tab.check();

	// The columns follow the content
	pHidden->show();
	Tab::wait();
	tab.check();
	CHECK(pHidden->isVisible());

	// Something as high as all the rest: no column is empty
	Tab high;
	high.add(900);
	high.add(50);
	high.add(50);
	high.end();
	high.resize(1250, 300);
	CHECK_EQUAL(high.pFlow->getColumnCount(), 3);
	high.check();

	// Less blocks than columns, or nothing
	Tab small;
	small.add(50);
	small.end();
	small.resize(1600, 300);
	CHECK_EQUAL(small.pFlow->getColumnCount(), 1);
	small.blocks[0]->hide();
	Tab::wait();
	small.check();
	Tab empty;
	empty.area.show();
	empty.resize(1600, 300);
	CHECK_EQUAL(empty.pFlow->getColumnCount(), 1);
}

TEST(columns, "the content can be replaced while there are several columns")
{
	Tab tab;
	for (int i=0; i<5; ++i)
	{
		tab.add(100+10*i);
	}
	tab.end();
	tab.resize(1250, 300);
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 3);
	tab.pFlow->reset();
	CHECK_EQUAL(tab.pFlow->getLayout()->count(), 6);
	for (int i=0; i<5; ++i)
	{
		CHECK(tab.pFlow->getLayout()->itemAt(i)->widget()==tab.blocks[size_t(i)]);
	}
	while (QLayoutItem* pItem = tab.pFlow->getLayout()->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	tab.blocks.clear();
	tab.titles.clear();
	tab.add(80);
	tab.add(80);
	tab.end();
	CHECK_EQUAL(tab.pFlow->getColumnCount(), 2);
	tab.check();
}

TEST(columns, "any content, in any tab")
{
	QRandomGenerator random(5);
	for (int trial=0; trial<60; ++trial)
	{
		Tab tab;
		const int count = random.bounded(1, 16);
		for (int i=0; i<count; ++i)
		{
			const bool bTitle = i+1<count && random.bounded(4)==0;
			tab.add(bTitle ? 20 : random.bounded(20, 400), bTitle);
			if (!bTitle && random.bounded(5)==0)
			{
				tab.blocks.back()->hide();
			}
		}
		tab.end();
		for (int i=0; i<4; ++i)
		{
			tab.resize(random.bounded(330, 1900), random.bounded(200, 900));
			tab.check();
			if (!TabShape::isWide(&tab.area))
			{
				CHECK_EQUAL(tab.pFlow->getColumnCount(), 1);
			}
		}
	}
}

TEST(columns, "a title can start a column after the content of the title before it")
{
	QWidget owner;
	ColumnFlow* pFlow = new ColumnFlow(&owner);
	std::vector<QWidget*> widgets;
	for (int i=0; i<3; ++i)
	{
		// As in the tab Song: no break between a title and its content, nor after it
		pFlow->addBreak(true);
		for (int height : {20, 100})
		{
			widgets.push_back(new QWidget(&owner));
			widgets.back()->setFixedHeight(height);
			pFlow->getLayout()->addWidget(widgets.back());
		}
	}
	owner.resize(1200, 300);
	owner.show();
	QEventLoop loop;
	QTimer::singleShot(50, &loop, &QEventLoop::quit);
	loop.exec();
	CHECK_EQUAL(pFlow->getColumnCount(), 3);
	for (size_t i=0; i<widgets.size(); i+=2)
	{
		CHECK(widgets[i]->x()==widgets[i+1]->x() && widgets[i]->y()==widgets[0]->y() && widgets[i+1]->y()>widgets[i]->y());
	}
}

TEST(columns, "the columns stay wide enough for the tables")
{
	Tab tab;
	for (int i=0; i<8; ++i)
	{
		tab.add(100);
	}
	tab.end();
	int last = 2;
	for (int width=700; width<2000; width+=50)
	{
		tab.resize(width, 300);
		const int columns = tab.pFlow->getColumnCount();
		CHECK(columns>=last);
		CHECK(tab.blocks[0]->width()>=(columns>2 ? 380 : 300));
		last = columns;
	}
	CHECK_EQUAL(last, 4);
}
