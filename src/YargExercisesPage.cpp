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

#include "YargExercisesPage.h"
#include "Icons.h"
#include "PatternView.h"

#include <QtCore/QDir>
#include <QtCore/QLocale>
#include <QtCore/QtMath>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>

namespace
{
	const QColor COLOR_GOOD(60, 170, 90);

	QString color(const QString& text, const QColor& color)
	{
		return QString("<span style=\"color:%1\">%2</span>").arg(color.name(), text);
	}
}

YargExercisesPage::YargExercisesPage(Songs* pSongs, QWidget* pParent):QWidget(pParent),
	_pSongs(pSongs),
	_run(0)
{
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	_pLabelIntro = new QLabel(this);
	_pLabelIntro->setObjectName("labelYargExercises");
	_pLabelIntro->setWordWrap(true);
	_pLabelIntro->setTextFormat(Qt::PlainText);
	pLayout->addWidget(_pLabelIntro);

	QScrollArea* pArea = new QScrollArea(this);
	pArea->setWidgetResizable(true);
	pArea->setFrameShape(QFrame::NoFrame);
	_pContent = new QWidget(pArea);
	_pLayoutContent = new QVBoxLayout(_pContent);
	_pLayoutContent->setContentsMargins(0, 0, 0, 0);
	pArea->setWidget(_pContent);
	pLayout->addWidget(pArea, 1);

	QHBoxLayout* pLayoutButtons = new QHBoxLayout();
	_pButtonAll = new QPushButton(tr("Select All"), this);
	_pButtonAll->setObjectName("buttonYargSelectAll");
	_pButtonMastered = new QPushButton(tr("Select the Mastered Ones"), this);
	_pButtonMastered->setObjectName("buttonYargSelectMastered");
	_pButtonMastered->setToolTip(tr("The exercises with %1 % or more in each part, the last time that you played them").arg(int(YargExercise::GOOD_PERCENT)));
	_pButtonRemove = new QPushButton(Icons::get(Icons::TRASH), tr("Remove from YARG"), this);
	_pButtonRemove->setObjectName("buttonYargRemove");
	_pButtonRemove->setToolTip(tr("To the recycle bin. Your scores of these exercises stay in YARG"));
	pLayoutButtons->addWidget(_pButtonAll);
	pLayoutButtons->addWidget(_pButtonMastered);
	pLayoutButtons->addStretch(1);
	pLayoutButtons->addWidget(_pButtonRemove);
	pLayout->addLayout(pLayoutButtons);
	_pLabelState = new QLabel(this);
	_pLabelState->setObjectName("labelYargManagerState");
	_pLabelState->setWordWrap(true);
	_pLabelState->setTextFormat(Qt::PlainText);
	pLayout->addWidget(_pLabelState);

	connect(_pButtonAll, &QPushButton::clicked, this, [this]()
	{
		const bool bAll = std::all_of(_rows.begin(), _rows.end(), [](const Row& row) {return row.pCheck->isChecked();});
		for (const Row& row : _rows)
		{
			row.pCheck->setChecked(!bAll);
		}
	});
	connect(_pButtonMastered, &QPushButton::clicked, this, [this]()
	{
		for (const Row& row : _rows)
		{
			row.pCheck->setChecked(row.bMastered);
		}
	});
	connect(_pButtonRemove, &QPushButton::clicked, this, [this]() {remove();});
	connect(_pSongs, &Songs::signalExercisesChanged, this, [this]() {refresh();});
	refresh();
}

void YargExercisesPage::refresh()
{
	++_run;
	const int run = _run;
	_rows.clear();
	while (QLayoutItem* pItem = _pLayoutContent->takeAt(0))
	{
		delete pItem->widget();
		delete pItem;
	}
	const QString directory = QDir::toNativeSeparators(_pSongs->getExerciseDirectory());
	const std::vector<Songs::WrittenExercise>& exercises = _pSongs->getWrittenExercises();
	_pLabelIntro->setText(exercises.empty() ? tr("eProDrums has not written any exercise in %1 yet. Your real songs are never listed here, and never removed.").arg(directory)
		: tr("These are the exercises that eProDrums wrote in %1. Your real songs are never listed here, and never removed.").arg(directory));
	for (size_t i=0; i<exercises.size(); ++i)
	{
		Row row;
		row.exercise = exercises[i];
		const YargExercise::Info& info = row.exercise.info;
		QFrame* pFrame = new QFrame(_pContent);
		pFrame->setFrameShape(QFrame::StyledPanel);
		QVBoxLayout* pLayout = new QVBoxLayout(pFrame);
		QHBoxLayout* pLayoutTitle = new QHBoxLayout();
		row.pCheck = new QCheckBox(info.title, pFrame);
		row.pCheck->setObjectName("checkYargExercise");
		QFont font = row.pCheck->font();
		font.setBold(true);
		row.pCheck->setFont(font);
		pLayoutTitle->addWidget(row.pCheck, 1);
		QPushButton* pButtonEdit = new QPushButton(Icons::get(Icons::EDIT), tr("Edit..."), pFrame);
		pButtonEdit->setObjectName("buttonYargEdit");
		pButtonEdit->setEnabled(info.bRecipe);
		pButtonEdit->setToolTip(info.bRecipe ? tr("Change its parts, its tempo or its sounds: it is written again in the same place") : tr("Made by an older version of eProDrums: it can't be changed"));
		QPushButton* pButtonScore = new QPushButton(Icons::get(Icons::SCORE_TEXT), tr("Score"), pFrame);
		pButtonScore->setObjectName("buttonYargManagerScore");
		pButtonScore->setEnabled(info.bRecipe);
		QPushButton* pButtonFolder = new QPushButton(Icons::get(Icons::OPEN), tr("Folder"), pFrame);
		pLayoutTitle->addWidget(pButtonEdit);
		pLayoutTitle->addWidget(pButtonScore);
		pLayoutTitle->addWidget(pButtonFolder);
		pLayout->addLayout(pLayoutTitle);
		connect(pButtonEdit, &QPushButton::clicked, this, [this, info]() {emit signalEdit(info);});
		connect(pButtonScore, &QPushButton::clicked, this, [this, info]() {emit signalScore(info.recipe);});
		connect(pButtonFolder, &QPushButton::clicked, this, [info]() {QDesktopServices::openUrl(QUrl::fromLocalFile(info.directory));});
		connect(row.pCheck, &QCheckBox::toggled, this, [this]() {updateWidgets();});

		QStringList facts;
		if (info.date.isValid())
		{
			facts << tr("Made on %1").arg(QLocale().toString(info.date.date(), QLocale::ShortFormat));
		}
		if (info.bRecipe)
		{
			facts << tr("%1 bpm").arg(info.recipe.tempo);
		}
		if (info.length>0)
		{
			facts << YargExercise::getLengthText(info.length);
		}
		if (info.bRecipe)
		{
			const QString parts = info.recipe.parts.size()==1 ? tr("1 part") : tr("%1 parts").arg(info.recipe.parts.size());
			facts << (info.recipe.repeatCount>1 ? tr("%1, played %2 times").arg(parts).arg(info.recipe.repeatCount) : parts);
		}
		else
		{
			facts << tr("made by an older version of eProDrums");
		}
		QString text = facts.join(QString(" %1 ").arg(QChar(0xB7))).toHtmlEscaped();
		if (!info.sounds.isEmpty())
		{
			const bool bSimple = info.sounds==Songs::tr("Simple sounds");
			text += QString(" %1 ").arg(QChar(0xB7))+(bSimple ? color(info.sounds.toHtmlEscaped(), PatternView::COLOR_MISSED) : info.sounds.toHtmlEscaped());
		}
		QLabel* pLabelFacts = new QLabel(text, pFrame);
		pLabelFacts->setObjectName("labelYargFacts");
		pLabelFacts->setTextFormat(Qt::RichText);
		pLabelFacts->setWordWrap(true);
		pLayout->addWidget(pLabelFacts);

		const Songs::WrittenExercise& exercise = row.exercise;
		const QString lastDate = QLocale().toString(exercise.lastResult.date.date(), QLocale::ShortFormat);
		QLabel* pLabelPlays = new QLabel(exercise.playCount==0 ? tr("Not played in YARG yet.")
			: exercise.playCount==1 ? tr("Played once in YARG: %1 %, on %2.").arg(qFloor(exercise.lastPercent)).arg(lastDate)
			: tr("Played %1 times in YARG: %2 % the last time, best %3 %, last on %4.").arg(exercise.playCount).arg(qFloor(exercise.lastPercent)).arg(qFloor(exercise.bestPercent)).arg(lastDate), pFrame);
		pLabelPlays->setObjectName("labelYargPlays");
		pLabelPlays->setTextFormat(Qt::PlainText);
		pLabelPlays->setWordWrap(true);
		pLayout->addWidget(pLabelPlays);

		row.pLabelResults = new QLabel(pFrame);
		row.pLabelResults->setObjectName("labelYargResults");
		row.pLabelResults->setTextFormat(Qt::RichText);
		row.pLabelResults->setWordWrap(true);
		row.pLabelResults->hide();
		pLayout->addWidget(row.pLabelResults);
		row.pButtonNext = new QPushButton(tr("Make the Next Exercise with Them..."), pFrame);
		row.pButtonNext->setObjectName("buttonYargNext");
		row.pButtonNext->hide();
		pLayout->addWidget(row.pButtonNext, 0, Qt::AlignLeft);
		row.bMastered = exercise.playCount>0 && exercise.lastPercent>=YargExercise::GOOD_PERCENT; // Until the result of each part is read
		_pLayoutContent->addWidget(pFrame);
		_rows.push_back(row);

		if (exercise.playCount>0 && info.bRecipe)
		{
			row.pLabelResults->setText(tr("Your last play is being read..."));
			row.pLabelResults->show();
			_pSongs->readExerciseResults(exercise, this, [this, run, i](const std::vector<YargExercise::PartResult>& results)
			{
				if (run==_run)
				{
					setResults(i, results);
				}
			});
		}
	}
	_pLayoutContent->addStretch(1);
	updateWidgets();
	emit signalCountChanged(getCount());
}

void YargExercisesPage::setResults(size_t index, const std::vector<YargExercise::PartResult>& results)
{
	if (index>=_rows.size())
	{
		return;
	}
	Row& rRow = _rows[index];
	const YargExercise::Recipe& recipe = rRow.exercise.info.recipe;
	if (results.size()!=recipe.parts.size())
	{
		rRow.pLabelResults->setText(tr("The replay of your last play is not found: the result of each part is not known."));
		updateWidgets();
		return;
	}
	rRow.results = results;
	QString rows;
	std::vector<size_t> weak;
	for (size_t i=0; i<results.size(); ++i)
	{
		const YargExercise::PartResult& result = results[i];
		if (!result.isGood() && result.noteCount>0)
		{
			weak.push_back(i);
		}
		const QString percent = result.noteCount>0 ? color(QString("<b>%1 %</b>").arg(result.getPercent()), result.isGood() ? COLOR_GOOD : PatternView::COLOR_MISSED) : QString("-");
		rows += QString("<tr><td>%1&nbsp;&nbsp;&nbsp;</td><td align=\"right\">%2</td></tr>").arg(recipe.parts[i].name.toHtmlEscaped(), percent);
	}
	QString text = tr("Your last play in YARG, part by part:").toHtmlEscaped()+"<table>"+rows+"</table>";
	text += weak.empty() ? tr("All the parts are at %1 % or more.").arg(int(YargExercise::GOOD_PERCENT)).toHtmlEscaped()
		: (weak.size()==1 ? tr("1 part is under %2 %.") : tr("%1 parts are under %2 %.").arg(weak.size())).arg(int(YargExercise::GOOD_PERCENT)).toHtmlEscaped();
	rRow.pLabelResults->setText(text);
	rRow.bMastered = weak.empty();
	if (!weak.empty() && weak.size()<recipe.parts.size())
	{
		YargExercise::Recipe next = recipe;
		next.parts.clear();
		for (size_t i : weak)
		{
			next.parts.push_back(recipe.parts[i]);
		}
		const QString title = rRow.exercise.info.title;
		disconnect(rRow.pButtonNext, nullptr, this, nullptr);
		connect(rRow.pButtonNext, &QPushButton::clicked, this, [this, next, title]() {emit signalNext(next, title);});
		rRow.pButtonNext->show();
	}
	updateWidgets();
}

void YargExercisesPage::remove()
{
	QStringList directories;
	for (const Row& row : _rows)
	{
		if (row.pCheck->isChecked())
		{
			directories << row.exercise.info.directory;
		}
	}
	if (directories.isEmpty())
	{
		return;
	}
	int count = 0;
	const QString& error = _pSongs->removeExercises(directories, &count); // The list is read again
	QStringList texts;
	if (count>0)
	{
		texts << (count==1 ? tr("1 exercise is in the recycle bin.") : tr("%1 exercises are in the recycle bin.").arg(count)) << tr("Scan the songs in YARG. Your scores of these exercises stay in YARG.");
	}
	if (!error.isEmpty())
	{
		texts << error;
	}
	_pLabelState->setText(texts.join(' '));
}

void YargExercisesPage::updateWidgets()
{
	const int checked = int(std::count_if(_rows.begin(), _rows.end(), [](const Row& row) {return row.pCheck->isChecked();}));
	_pButtonAll->setEnabled(!_rows.empty());
	_pButtonMastered->setEnabled(std::any_of(_rows.begin(), _rows.end(), [](const Row& row) {return row.bMastered;}));
	_pButtonRemove->setEnabled(checked>0);
	_pButtonRemove->setText(checked>1 ? tr("Remove %1 Exercises from YARG").arg(checked) : tr("Remove from YARG"));
}
