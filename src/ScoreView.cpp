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
#include "ScoreView.h"
#include "CenteredText.h"
#include "ExerciseReportView.h"
#include "Icons.h"

#include <QtCore/QXmlStreamReader>
#include <QtGui/QHelpEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QTextDocument>
#include <QtPrintSupport/QPrinter>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QToolTip>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace
{
	const int MARGIN(16);				// Around the paper and in it, in pixels
	const int SMALL_MARGIN(8);			// In the paper on the full screen, without a margin around it
	const int PROGRESS_WIDTH(420);
	const int MAX_WIDTH(1300);			// Of the drawing
	const double MIN_LINES(3);			// Visible lines of the score on the full screen
	const int REFRESH_PERIOD(16);		// ms
	const double CLEF_WIDTH(9);			// In the unit of the drawing: a space of the staff
	const double CURSOR_MARGIN(3.5);	// Above and under the staff
	const double BAR_MARGIN(1.6);		// Before the first note of a bar
	const double EPSILON(1e-6);
	const double MIN_REPEAT(0.02);		// Between a note and its repetition by a sign %, in whole notes: a flam is shorter
	const double POINT_SIZE(0.8);		// Result in a bar with the sign %, for the width of a note
	const double MAX_REPORT(0.62);		// Of the height
	const int COUNTER_HEIGHT(26);		// On the cursor, in pixels
	const int NUMBER_HEIGHT(22);
	const double LARGE_FONT(1.35);		// Read from the drum kit, on the full screen

	const QColor COLOR_CURSOR(30, 110, 230);
	const QColor COLOR_WORK(220, 30, 30, 45);		// Bars with the most errors
	const QColor COLOR_PRACTICE(30, 110, 230, 40);	// Bars being played
	const double MIN_CROSS(7);						// Pixels
	const QColor COLOR_HOVER(30, 110, 230, 22);
}

ScoreView::ScoreView(ExercisePlayer* pPlayer, QWidget* pParent): QAbstractScrollArea(pParent),
	_pPlayer(pPlayer),
	_pButton(new QPushButton(viewport())),
	_pOtherButton(new QPushButton(viewport())),
	_pAdd(new QFrame(this)),
	_bAdd(false),
	_pReport(new ExerciseReportView(this)),
	_bReport(false),
	_bMargins(false),
	_scale(1),
	_left(0),
	_top(0),
	_bLiveColors(true),
	_bFullScreen(false),
	_lastSystem(-1),
	_firstBar(-1),
	_lastBar(-1),
	_hoveredBar(-1),
	_pressedBar(-1),
	_bDragged(false)
{
	setFrameShape(QFrame::NoFrame);
	_pButton->setObjectName("buttonScoreMessage");
	_pButton->hide();
	connect(_pButton, &QPushButton::clicked, this, &ScoreView::signalButton);
	_pOtherButton->setObjectName("buttonScoreMessageOther");
	_pOtherButton->hide();
	connect(_pOtherButton, &QPushButton::clicked, this, &ScoreView::signalOtherButton);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	viewport()->setMouseTracking(true);
	createProgress();
	_pAdd->setObjectName("frameAddToPack");
	_pAdd->setAutoFillBackground(true);
	QHBoxLayout* pAddLayout = new QHBoxLayout(_pAdd);
	pAddLayout->addWidget(new QLabel(tr("This score is not in your scores: its results are not recorded."), _pAdd), 1);
	QPushButton* pButtonAdd = new QPushButton(Icons::get(Icons::ADD), tr("Add to My Scores"), _pAdd);
	pButtonAdd->setObjectName("buttonAddToPack");
	pButtonAdd->setFocusPolicy(Qt::NoFocus);
	connect(pButtonAdd, &QPushButton::clicked, this, &ScoreView::signalAdd);
	pAddLayout->addWidget(pButtonAdd);
	_pAdd->hide();
	_timer.setInterval(REFRESH_PERIOD);
	_timer.setTimerType(Qt::PreciseTimer);
	connect(&_timer, &QTimer::timeout, this, [this]()
	{
		const ExercisePlayer::Position position = _pPlayer->getPosition();
		showSystem(getSystem(_pPlayer->getScore().getDrawnMoment(position.moment)));
		viewport()->update();
	});
	connect(pPlayer, &ExercisePlayer::signalScoreChanged, this, &ScoreView::onScoreChanged);
	connect(pPlayer, &ExercisePlayer::signalStateChanged, this, &ScoreView::onStateChanged);
	connect(pPlayer, &ExercisePlayer::signalReportChanged, viewport(), QOverload<>::of(&QWidget::update));
	onScoreChanged();
}

ScoreView::~ScoreView()
{
}

void ScoreView::createProgress()
{
	_pProgress = new QFrame(viewport());
	_pProgress->setObjectName("frameDrawingScore");
	_pProgress->setFrameShape(QFrame::StyledPanel);
	_pProgress->setAutoFillBackground(true);
	_pProgress->setFixedWidth(PROGRESS_WIDTH);
	QVBoxLayout* pLayout = new QVBoxLayout(_pProgress);
	pLayout->setContentsMargins(20, 16, 20, 16);
	pLayout->setSpacing(10);
	_pLabelProgress = new QLabel(_pProgress);
	_pLabelProgress->setObjectName("labelDrawingScore");
	_pLabelProgress->setTextFormat(Qt::PlainText);
	_pLabelProgress->setWordWrap(true);
	QFont titleFont = font();
	titleFont.setBold(true);
	_pLabelProgress->setFont(titleFont);
	pLayout->addWidget(_pLabelProgress);
	QProgressBar* pBar = new QProgressBar(_pProgress);
	pBar->setRange(0, 0); // LilyPond does not tell where it is
	pBar->setTextVisible(false);
	pLayout->addWidget(pBar);
	QLabel* pLabelHelp = new QLabel(tr("LilyPond draws a score the first time that it is opened. A long song can need a minute. You can use the other exercises meanwhile."), _pProgress);
	pLabelHelp->setWordWrap(true);
	pLayout->addWidget(pLabelHelp);
	QHBoxLayout* pButtons = new QHBoxLayout;
	_pLabelElapsed = new QLabel(_pProgress);
	_pLabelElapsed->setObjectName("labelElapsed");
	pButtons->addWidget(_pLabelElapsed, 1);
	QPushButton* pButtonCancel = new QPushButton(tr("Cancel"), _pProgress);
	pButtonCancel->setObjectName("buttonCancelScore");
	pButtonCancel->setFocusPolicy(Qt::NoFocus);
	connect(pButtonCancel, &QPushButton::clicked, this, &ScoreView::signalCancel);
	pButtons->addWidget(pButtonCancel);
	pLayout->addLayout(pButtons);
	_pProgress->hide();
	_timerElapsed.setInterval(1000);
	connect(&_timerElapsed, &QTimer::timeout, this, &ScoreView::updateProgress);
}

void ScoreView::showProgress(const QString& text)
{
	if (text.isEmpty())
	{
		_timerElapsed.stop();
		_pProgress->hide();
	}
	else
	{
		_elapsed.start();
		_timerElapsed.start();
		_pLabelProgress->setText(text);
		updateProgress();
		_pProgress->show();
		_pProgress->raise();
	}
	updateButton();
	viewport()->update();
}

void ScoreView::updateProgress()
{
	const int seconds = int(_elapsed.elapsed()/1000);
	_pLabelElapsed->setText(seconds<60 ? tr("%1 s").arg(seconds) : tr("%1 min %2 s").arg(seconds/60).arg(seconds%60, 2, 10, QChar('0')));
}

int ScoreView::getMargin() const
{
	return _bFullScreen ? 0 : MARGIN;
}

int ScoreView::getPadding() const
{
	return _bFullScreen ? SMALL_MARGIN : MARGIN;
}

QColor ScoreView::getColor(ScoreMatcher::Status status)
{
	switch (status)
	{
	case ScoreMatcher::RIGHT:
		return QColor(0, 150, 60);
	case ScoreMatcher::MISSING:
		return QColor(230, 130, 0);
	case ScoreMatcher::PENDING:
		return QColor(Qt::black);
	case ScoreMatcher::TOO_LOUD:
	case ScoreMatcher::TOO_SOFT:
		return QColor(150, 50, 200);
	default:
		return QColor(220, 30, 30);
	}
}

void ScoreView::setLiveColors(bool state)
{
	_bLiveColors = state;
	viewport()->update();
}

void ScoreView::setFullScreen(bool state)
{
	_bFullScreen = state;
	_lastSystem = -1;
	setVerticalScrollBarPolicy(state ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAsNeeded); // The wheel is enough
	setMouseHidden(false);
	QFont reportFont = font();
	reportFont.setPointSizeF(font().pointSizeF()*(state ? LARGE_FONT : 1));
	_pReport->setFont(reportFont);
	updateReport();
	updateLayout();
	emit signalFullScreenChanged();
}

void ScoreView::setMouseHidden(bool state)
{
	setHoveredBar(-1);
	if (state)
	{
		viewport()->setCursor(Qt::BlankCursor);
	}
}

void ScoreView::setSelection(int firstBar, int lastBar)
{
	const int count = _pRenderer ? int(_pPlayer->getScore().getDrawnMeasures().size()) : 0;
	const int first = firstBar<count ? std::max(-1, firstBar) : -1;
	const int last = first<0 || lastBar<0 ? -1 : std::clamp(lastBar, first, count-1);
	if (first!=_firstBar || last!=_lastBar)
	{
		_firstBar = first;
		_lastBar = last;
		viewport()->update();
		emit signalSelectionChanged();
	}
}

void ScoreView::showBar(int bar)
{
	const std::vector<Score::Measure>& bars = _pPlayer->getScore().getDrawnMeasures();
	if (_pRenderer && bar>=0 && !bars.empty())
	{
		_lastSystem = -1;
		showSystem(getSystem(std::max(0., bars[std::min(bar, int(bars.size())-1)].begin)));
	}
}

void ScoreView::setMessage(const QString& text, const QString& button, const QString& otherButton)
{
	_message = text;
	_pButton->setText(button);
	_pOtherButton->setText(otherButton);
	updateButton();
	viewport()->update();
}

void ScoreView::setReportVisible(bool state, bool bScroll)
{
	_bReport = state;
	updateReport();
	if (state && bScroll)
	{
		showBar(_pReport->getReport().firstWorkBar);
	}
	viewport()->update();
}

void ScoreView::setAddVisible(bool state)
{
	_bAdd = state;
	updateReport();
	updateLayout();
}

void ScoreView::updateReport()
{
	const bool bVisible = _bReport && _pRenderer;
	const int reportWidth = width()-(_bFullScreen ? 0 : verticalScrollBar()->sizeHint().width());
	const int maxHeight = int(height()*MAX_REPORT);
	const int reportHeight = bVisible ? std::min(maxHeight, _pReport->updateHeight(reportWidth, maxHeight)) : 0;
	const int addHeight = _bAdd ? _pAdd->sizeHint().height() : 0;
	if ((viewportMargins().bottom()!=reportHeight || viewportMargins().top()!=addHeight) && !_bMargins)
	{
		_bMargins = true; // It calls resizeEvent()
		setViewportMargins(0, addHeight, 0, reportHeight);
		_bMargins = false;
	}
	_pAdd->setGeometry(0, 0, width(), addHeight);
	_pAdd->setVisible(_bAdd);
	_pReport->setGeometry(0, height()-reportHeight, reportWidth, reportHeight);
	_pReport->setVisible(bVisible);
	emit signalReportChanged();
}

void ScoreView::updateButton()
{
	_pButton->setVisible(!_pRenderer && !_pButton->text().isEmpty());
	_pButton->adjustSize();
	_pButton->move((viewport()->width()-_pButton->width())/2, viewport()->height()*2/3);
	_pOtherButton->setVisible(!_pRenderer && !_pOtherButton->text().isEmpty());
	_pOtherButton->adjustSize();
	_pOtherButton->move((viewport()->width()-_pOtherButton->width())/2, _pButton->geometry().bottom()+MARGIN/2);
	_pProgress->setFixedWidth(std::min(PROGRESS_WIDTH, std::max(100, viewport()->width()-2*MARGIN)));
	_pProgress->resize(_pProgress->width(), _pProgress->layout()->totalHeightForWidth(_pProgress->width()));
	_pProgress->move((viewport()->width()-_pProgress->width())/2, std::max(0, (viewport()->height()-_pProgress->height())/2));
}

void ScoreView::onScoreChanged()
{
	_pRenderer.reset();
	if (!_pPlayer->getScore().isEmpty())
	{
		_pRenderer.reset(new QSvgRenderer(_pPlayer->getScore().getSvg()));
		_pRenderer->setAspectRatioMode(Qt::KeepAspectRatio);
	}
	_hoveredBar = -1;
	_pressedBar = -1;
	setSelection(-1, -1);
	readDrawing();
	updateLayout();
	verticalScrollBar()->setValue(0);
}

void ScoreView::onStateChanged()
{
	_lastSystem = -1;
	setHoveredBar(-1);
	_pressedBar = -1;
	if (_pPlayer->isPlaying())
	{
		_timer.start();
	}
	else
	{
		_timer.stop();
	}
	viewport()->update();
}

/**
 * The bars with the sign % play notes that are drawn before them: their results are in these bars, where the user reads.
 */
void ScoreView::readPlaces()
{
	const Score& score = _pPlayer->getScore();
	std::map<int, double> moments;
	for (const Score::DrawnNote& note : score.getDrawnNotes()) {moments[note.index] = note.moment;}
	const std::vector<Score::Note>& notes = score.getNotes();
	for (size_t i=0; i<notes.size(); ++i)
	{
		const Score::Note& note = notes[i];
		if (note.bSecond) // Same drawing as the first hit
		{
			const auto first = std::find_if(notes.rbegin()+(notes.size()-i), notes.rend(), [&note](const Score::Note& other) {return other.index==note.index && !other.bSecond;});
			_places.push_back(first==notes.rend() ? Place{QRectF(), 0} : Place(_places[size_t(notes.rend()-first)-1]));
			continue;
		}
		Place place{QRectF(), 0};
		const auto it = _notes.find(note.index);
		if (it!=_notes.end())
		{
			place.rect = it->second;
			const double moment = moments[note.index];
			if (note.drawnMoment>moment+MIN_REPEAT && !_systems.empty())
			{
				const QLineF& line = getCursor(note.drawnMoment);
				const double height = it->second.center().y()-_systems[getSystem(moment)].staff.center().y();
				const double size = it->second.width()*POINT_SIZE;
				const bool bNote = std::any_of(moments.begin(), moments.end(), [&note](const auto& drawn) {return std::abs(drawn.second-note.drawnMoment)<EPSILON;});
				place.rect = QRectF(0, 0, size, size);
				place.rect.moveCenter(QPointF(line.x1()+(bNote ? 0 : size), line.center().y()+height)); // Not on the bar line
				place.repeat = qRound(note.drawnMoment*1000);
			}
		}
		if (note.padType>=0 && place.repeat==0 && !place.rect.isEmpty() && !_systems.empty())
		{
			_heights.insert(std::make_pair(ScoreMatcher::getInstrument(note.padType), place.rect.center().y()-_systems[getSystem(moments[note.index])].staff.center().y()));
		}
		_places.push_back(place);
	}
}

QRectF ScoreView::getRestHitRect(const ExercisePlayer::RestHit& restHit) const
{
	const std::vector<ScoreMatcher::Hit>& hits = _pPlayer->getHits();
	const Score& score = _pPlayer->getScore();
	const int system = _pRenderer ? getSystem(score.getDrawnMoment(restHit.moment)) : -1;
	const QLineF& line = getPlayedCursor(restHit.moment);
	if (system<0 || line.isNull() || _notes.empty() || restHit.hit>=int(hits.size()))
	{
		return QRectF();
	}

	// Usual place of the instruments which are not in this score, from the middle of the staff
	static const std::map<int, int> POSITIONS = {{Pad::HIHAT, 5}, {Pad::RIDE, 4}, {Pad::RIGHT_CRASH, 6}, {Pad::TOM1, 3}, {Pad::TOM2, 2}, {Pad::SNARE, 1}, {Pad::TOM3, -1}, {Pad::BASS_DRUM, -3}};
	const QRectF& staff = _systems[system].staff;
	const int instrument = ScoreMatcher::getInstrument(hits[restHit.hit].padType);
	const auto height = _heights.find(instrument);
	const auto position = POSITIONS.find(instrument);
	const double y = staff.center().y()+(height!=_heights.end() ? height->second : position!=POSITIONS.end() ? -position->second*staff.height()/8 : 0);
	const double size = _notes.begin()->second.height();
	const QRectF& rect = toView(QRectF(line.x1()-size/2, y-size/2, size, size));
	const double margin = std::max(0., (MIN_CROSS-rect.width())/2);
	return rect.adjusted(-margin, -margin, margin, margin);
}

/**
 * A red cross where the user has played, but nothing is written.
 */
void ScoreView::drawRestHits(QPainter& rPainter) const
{
	for (const ExercisePlayer::RestHit& hit : _pPlayer->getLastRestHits())
	{
		const QRectF& rect = getRestHitRect(hit);
		if (rect.isEmpty() || !rect.intersects(viewport()->rect()))
		{
			continue;
		}
		for (const bool bBorder : {true, false}) // Readable on the lines of the staff
		{
			rPainter.setPen(QPen(bBorder ? QColor(Qt::white) : getColor(ScoreMatcher::WRONG_PAD), rect.width()*(bBorder ? 0.5 : 0.25), Qt::SolidLine, Qt::RoundCap));
			rPainter.drawLine(rect.topLeft(), rect.bottomRight());
			rPainter.drawLine(rect.topRight(), rect.bottomLeft());
		}
	}
}

QRectF ScoreView::getNoteRect(int note) const
{
	return _pRenderer && note>=0 && note<int(_places.size()) && !_places[note].rect.isEmpty() ? toView(_places[note].rect) : QRectF();
}

void ScoreView::readDrawing()
{
	_notes.clear();
	_places.clear();
	_systems.clear();
	_heights.clear();
	if (!_pRenderer || !_pRenderer->isValid())
	{
		_pRenderer.reset();
		return;
	}

	const Score& score = _pPlayer->getScore();
	const auto getBounds = [this](const QString& id) {return _pRenderer->transformForElement(id).mapRect(_pRenderer->boundsOnElement(id));};
	std::vector<std::pair<double, QRectF>> bars;
	QXmlStreamReader reader(score.getSvg());
	while (!reader.atEnd())
	{
		if (reader.readNext()!=QXmlStreamReader::StartElement)
		{
			continue;
		}
		const QString id = reader.attributes().value("id").toString();
		if (id.startsWith("staff"))
		{
			_systems.push_back(System{getBounds(id), 0, 0, std::vector<QPointF>(), std::vector<QPointF>()});
		}
		else if (id.startsWith("bar"))
		{
			const QRectF& rect = getBounds(id);
			if (rect.height()>0)
			{
				bars.push_back(std::make_pair(id.mid(3).section('_', 0, 0).toDouble(), rect));
			}
		}
	}
	std::sort(_systems.begin(), _systems.end(), [](const System& a, const System& b) {return a.staff.top()<b.staff.top();});
	if (_systems.empty())
	{
		return;
	}

	const auto findSystem = [this](const QRectF& rect) -> System&
	{
		const double y = rect.center().y();
		return *std::min_element(_systems.begin(), _systems.end(), [y](const System& a, const System& b)
		{
			return std::abs(a.staff.center().y()-y)<std::abs(b.staff.center().y()-y);
		});
	};
	for (const std::pair<double, QRectF>& bar : bars)
	{
		System& rSystem = findSystem(bar.second);
		rSystem.end = std::max(rSystem.end, bar.first);
		rSystem.points.push_back(QPointF(bar.first, bar.second.center().x()));
		rSystem.bars.push_back(QPointF(bar.first, bar.second.left()));
	}
	for (size_t i=1; i<_systems.size(); ++i)
	{
		_systems[i].begin = _systems[i-1].end;
		_systems[i].end = std::max(_systems[i].end, _systems[i].begin);
	}
	for (const Score::DrawnNote& note : score.getDrawnNotes())
	{
		const QString id = Score::getNoteId(note.index);
		if (!_pRenderer->elementExists(id))
		{
			continue;
		}
		const QRectF& rect = getBounds(id);
		_notes[note.index] = rect;
		System& rSystem = findSystem(rect);
		rSystem.end = std::max(rSystem.end, note.moment);

		// The bar line is before the note
		const QPointF point(note.moment, rect.center().x());
		std::vector<QPointF>& rPoints = rSystem.points;
		const auto it = std::find_if(rPoints.begin(), rPoints.end(), [&point](const QPointF& p) {return std::abs(p.x()-point.x())<EPSILON;});
		if (it==rPoints.end())
		{
			rPoints.push_back(point);
		}
		else
		{
			it->setY(std::max(it->y(), point.y())); // After the first hit of a flam
		}
	}
	// The staff of a legend has no bar line and no played note
	_systems.erase(std::remove_if(_systems.begin(), _systems.end(), [](const System& system) {return system.points.empty();}), _systems.end());
	for (System& rSystem : _systems)
	{
		if (std::none_of(rSystem.points.begin(), rSystem.points.end(), [&rSystem](const QPointF& p) {return p.x()<rSystem.begin+EPSILON;}))
		{
			rSystem.points.push_back(QPointF(rSystem.begin, rSystem.staff.left()+CLEF_WIDTH));
		}
		std::sort(rSystem.points.begin(), rSystem.points.end(), [](const QPointF& a, const QPointF& b) {return a.x()<b.x();});
	}
	readPlaces();
}

int ScoreView::getSystem(double drawnMoment) const
{
	for (size_t i=0; i<_systems.size(); ++i)
	{
		if (drawnMoment<_systems[i].end-EPSILON)
		{
			return int(i);
		}
	}
	return int(_systems.size())-1;
}

void ScoreView::setHint(const QString& text)
{
	if (text!=_hint)
	{
		_hint = text;
		viewport()->update();
	}
}

std::pair<int, int> ScoreView::getPlayedMeasures() const
{
	const ExerciseTake& take = _pPlayer->getTake();
	const int last = _pPlayer->getScore().getMeasureCount()-1;
	return _pPlayer->isPlaying() && take.isPractice() ? std::make_pair(take.firstMeasure, std::min(take.lastMeasure, last)) : std::make_pair(0, last);
}

std::pair<QString, QString> ScoreView::getCounters(const ExercisePlayer::Position& position) const
{
	std::pair<QString, QString> counters;
	const int passCount = _pPlayer->getPassCount();
	if (passCount!=1)
	{
		counters.first = passCount>0 ? QString("%1/%2").arg(position.pass+1).arg(passCount) : QString::number(position.pass+1);
	}
	const std::pair<int, int>& measures = getPlayedMeasures();
	const Score::Round& round = _pPlayer->getScore().getRound(position.moment, measures.first, measures.second);
	if (round.count>1)
	{
		counters.second = QString("%1/%2").arg(round.number).arg(round.count);
	}
	return counters;
}

void ScoreView::setNumber(const QString& text)
{
	if (text!=_number)
	{
		_number = text;
		viewport()->update();
	}
}

QLineF ScoreView::getPlayedCursor(double moment) const
{
	const Score& score = _pPlayer->getScore();
	if (score.isEmpty())
	{
		return QLineF();
	}
	double end = score.getPassageEnd(moment);
	const int lastMeasure = getPlayedMeasures().second;
	if (score.findMeasure(moment)==lastMeasure) // Then the first one is played again
	{
		const Score::Measure& measure = score.getMeasures()[lastMeasure];
		const double begin = std::max(0., measure.begin);
		end = std::min(end, score.getDrawnMoment(begin)+measure.begin+measure.length-begin);
	}
	return getCursor(score.getDrawnMoment(moment), end);
}

QLineF ScoreView::getCursor(double drawnMoment, double end) const
{
	const int index = getSystem(drawnMoment);
	if (index<0 || _systems[index].points.empty())
	{
		return QLineF();
	}
	const System& system = _systems[index];
	const std::vector<QPointF>::const_iterator next = std::upper_bound(system.points.begin(), system.points.end(), drawnMoment+EPSILON,
			[](double moment, const QPointF& p) {return moment<p.x();});
	double x = next==system.points.begin() ? next->y() : std::prev(next)->y();
	if (next!=system.points.begin() && next!=system.points.end())
	{
		const QPointF& previous = *std::prev(next);
		QPointF target = *next;
		if (target.x()>end-EPSILON) // The note after the repeat is not the next one
		{
			const auto bar = std::find_if(system.bars.begin(), system.bars.end(), [end](const QPointF& p) {return std::abs(p.x()-end)<EPSILON;});
			target = QPointF(end, bar==system.bars.end() ? previous.y() : bar->y());
		}
		if (target.x()>previous.x()+EPSILON)
		{
			x += std::max(0., target.y()-previous.y())*std::clamp((drawnMoment-previous.x())/(target.x()-previous.x()), 0., 1.);
		}
	}
	return QLineF(x, system.staff.top()-CURSOR_MARGIN, x, system.staff.bottom()+CURSOR_MARGIN);
}

void ScoreView::updateLayout()
{
	_page = QPixmap();
	_coloredNotes.clear();
	updateButton();
	const int viewWidth = viewport()->width();
	const int margin = getMargin();
	const int padding = getPadding();
	if (!_pRenderer || viewWidth<=4*MARGIN)
	{
		verticalScrollBar()->setRange(0, 0);
		viewport()->update();
		return;
	}

	const QRectF& viewBox = _pRenderer->viewBoxF();
	int maxWidth = MAX_WIDTH;
	if (_bFullScreen)
	{
		double lineHeight = 0;
		for (size_t i=1; i<_systems.size(); ++i)
		{
			lineHeight = std::max(lineHeight, _systems[i].staff.center().y()-_systems[i-1].staff.center().y());
		}
		maxWidth = lineHeight>0 ? int(viewBox.width()*height()/(MIN_LINES*lineHeight)) : viewWidth;
	}
	const int width = std::max(1, std::min(viewWidth-2*(margin+padding), maxWidth));
	const int height = qCeil(viewBox.height()*width/viewBox.width());
	const double oldScale = _scale;
	const int oldTop = _top;
	const int scroll = verticalScrollBar()->value();
	_scale = width/viewBox.width();
	_left = (viewWidth-width-2*padding)/2;

	// In the files of the previous versions, the texts are not in the drawing
	QTextDocument text;
	text.setDefaultFont(font());
	text.setDocumentMargin(0);
	QString html;
	const Score& score = _pPlayer->getScore();
	if (!score.bDrawnTexts && !score.title.isEmpty())
	{
		html += "<h2>"+score.title.toHtmlEscaped()+"</h2>";
	}
	if (!score.bDrawnTexts && !score.instructions.isEmpty())
	{
		html += "<p>"+score.instructions.toHtmlEscaped().replace('\n', "<br>")+"</p>";
	}
	text.setDefaultStyleSheet("* {color: black;}");
	text.setHtml(html.isEmpty() ? QString() : "<body>"+html+"</body>");
	text.setTextWidth(width);
	const int textHeight = html.isEmpty() ? 0 : qCeil(text.size().height());
	_top = (_bFullScreen && textHeight==0 ? 1 : 2)*padding+textHeight;

	const double ratio = devicePixelRatioF();
	_page = QPixmap(QSize(width+2*padding, _top+height)*ratio);
	_page.setDevicePixelRatio(ratio);
	_page.fill(Qt::white);
	QPainter painter(&_page);
	painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
	painter.save();
	painter.translate(padding, padding);
	text.drawContents(&painter);
	painter.restore();
	_pRenderer->render(&painter, QRectF(padding, _top, width, height));
	painter.end();

	verticalScrollBar()->setPageStep(viewport()->height());
	verticalScrollBar()->setSingleStep(40);
	verticalScrollBar()->setRange(0, std::max(0, _top+height+2*margin+padding-viewport()->height()));
	if (scroll>oldTop && oldScale>0 && oldScale!=_scale)
	{
		verticalScrollBar()->setValue(_top+qRound((scroll-oldTop)*_scale/oldScale)); // The same bars stay at the top
	}
	viewport()->update();
}

void ScoreView::resizeEvent(QResizeEvent* pEvent)
{
	QAbstractScrollArea::resizeEvent(pEvent);
	updateReport();
	updateLayout();
}

QRectF ScoreView::toView(const QRectF& rect) const
{
	const QPointF origin = _pRenderer->viewBoxF().topLeft();
	return QRectF((rect.topLeft()-origin)*_scale+QPointF(_left+getPadding(), getMargin()+_top-verticalScrollBar()->value()), rect.size()*_scale);
}

const QPixmap& ScoreView::getColoredNote(int index, ScoreMatcher::Status status)
{
	QPixmap& rPixmap = _coloredNotes[std::make_pair(index, int(status))];
	if (rPixmap.isNull())
	{
		const double ratio = devicePixelRatioF();
		const QSizeF size = _notes[index].size()*_scale;
		rPixmap = QPixmap((size*ratio).toSize()+QSize(2, 2));
		rPixmap.setDevicePixelRatio(ratio);
		rPixmap.fill(Qt::transparent);
		QPainter painter(&rPixmap);
		painter.setRenderHint(QPainter::Antialiasing);
		_pRenderer->render(&painter, Score::getNoteId(index), QRectF(QPointF(0, 0), size));
		painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
		painter.fillRect(QRectF(QPointF(0, 0), size+QSizeF(2, 2)), getColor(status));
	}
	return rPixmap;
}

QRectF ScoreView::getBarRect(int bar) const
{
	const std::vector<Score::Measure>& measures = _pPlayer->getScore().getDrawnMeasures();
	if (!_pRenderer || bar<0 || bar>=int(measures.size()))
	{
		return QRectF();
	}
	const double begin = std::max(0., measures[bar].begin);
	const double end = measures[bar].begin+measures[bar].length;
	const int system = getSystem(begin+10*EPSILON);
	const QLineF left = getCursor(begin);
	if (system<0 || left.isNull())
	{
		return QRectF();
	}
	double right = _systems[system].staff.right();
	if (end<_systems[system].end-EPSILON) // The cursor is on the first note of the next bar
	{
		right = getCursor(end).x1()-BAR_MARGIN;
	}
	return toView(QRectF(QPointF(left.x1()-BAR_MARGIN, left.y1()), QPointF(right, left.y2())));
}

int ScoreView::getBarAt(const QPointF& position) const
{
	const int count = _pRenderer && !_pPlayer->isPlaying() ? int(_pPlayer->getScore().getDrawnMeasures().size()) : 0;
	for (int bar=0; bar<count; ++bar)
	{
		if (getBarRect(bar).contains(position))
		{
			return bar;
		}
	}
	return -1;
}

void ScoreView::setHoveredBar(int bar)
{
	if (bar!=_hoveredBar)
	{
		_hoveredBar = bar;
		viewport()->update();
	}
	if (bar>=0)
	{
		viewport()->setCursor(Qt::PointingHandCursor);
	}
	else
	{
		viewport()->unsetCursor();
	}
}

void ScoreView::mousePressEvent(QMouseEvent* pEvent)
{
	_pressedBar = pEvent->button()==Qt::LeftButton ? getBarAt(pEvent->position()) : -1;
	_bDragged = false;
}

void ScoreView::mouseMoveEvent(QMouseEvent* pEvent)
{
	const int bar = getBarAt(pEvent->position());
	setHoveredBar(bar);
	if (_pressedBar>=0 && bar>=0 && (pEvent->buttons() & Qt::LeftButton) && (_bDragged || bar!=_pressedBar))
	{
		_bDragged = true;
		setSelection(std::min(_pressedBar, bar), std::max(_pressedBar, bar));
	}
}

void ScoreView::mouseReleaseEvent(QMouseEvent* pEvent)
{
	const int bar = _pressedBar;
	if (pEvent->button()!=Qt::LeftButton || bar<0)
	{
		return;
	}
	_pressedBar = -1;
	if (_bDragged || getBarAt(pEvent->position())!=bar)
	{
		return;
	}
	if ((pEvent->modifiers() & Qt::ShiftModifier) && _firstBar>=0)
	{
		setSelection(std::min(_firstBar, bar), std::max(_firstBar, bar));
	}
	else if (bar==_firstBar)
	{
		setSelection(-1, -1);
	}
	else
	{
		setSelection(bar, -1);
	}
}

/// Same thing as one click: the second one must not remove the mark
void ScoreView::mouseDoubleClickEvent(QMouseEvent*)
{
	_pressedBar = -1;
}

void ScoreView::drawBars(QPainter& rPainter, int firstBar, int lastBar, const QColor& color) const
{
	const int count = int(_pPlayer->getScore().getDrawnMeasures().size());
	for (int bar=firstBar; bar<=lastBar && bar<count; ++bar)
	{
		rPainter.fillRect(getBarRect(bar), color);
	}
}

/// Flag at the first bar, and color of the passage
void ScoreView::drawSelection(QPainter& rPainter) const
{
	if (_hoveredBar>=0)
	{
		const QRectF rect = getBarRect(_hoveredBar);
		rPainter.fillRect(rect, COLOR_HOVER);
		rPainter.setPen(COLOR_CURSOR);
		rPainter.drawText(rect.adjusted(4, 1, 0, 0), Qt::AlignLeft | Qt::AlignTop, QString::number(ExerciseReport::getBarNumber(_pPlayer->getScore(), _hoveredBar)));
	}
	if (_firstBar<0)
	{
		return;
	}
	if (_lastBar>=0)
	{
		drawBars(rPainter, _firstBar, _lastBar, COLOR_PRACTICE);
	}
	const auto drawMark = [&rPainter](const QPointF& top, double height, int direction)
	{
		const double size = std::clamp(height/7, 8., 20.);
		rPainter.setPen(QPen(COLOR_CURSOR, 3, Qt::SolidLine, Qt::RoundCap));
		rPainter.drawLine(top, top+QPointF(0, height));
		rPainter.setPen(Qt::NoPen);
		rPainter.setBrush(COLOR_CURSOR);
		rPainter.drawPolygon(QPolygonF({top, top+QPointF(direction*size, size/2), top+QPointF(0, size)}));
	};
	const QRectF first = getBarRect(_firstBar);
	drawMark(first.topLeft(), first.height(), 1);
	if (_lastBar>=0)
	{
		const QRectF last = getBarRect(_lastBar);
		drawMark(last.topRight(), last.height(), -1);
	}
}

void ScoreView::paintEvent(QPaintEvent*)
{
	QPainter painter(viewport());
	const bool bScore = _pRenderer && !_page.isNull();
	painter.fillRect(viewport()->rect(), bScore && _bFullScreen ? QColor(Qt::white) : palette().color(QPalette::Mid));
	if (!bScore)
	{
		if (!_pProgress->isHidden())
		{
			return;
		}
		painter.setPen(palette().color(QPalette::Text));
		QRect rect = viewport()->rect().adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
		if (!_pButton->isHidden())
		{
			rect.setBottom(_pButton->y()-MARGIN);
		}
		painter.drawText(rect, (_pButton->isHidden() ? Qt::AlignCenter : Qt::AlignHCenter | Qt::AlignBottom) | Qt::TextWordWrap,
				_message.isEmpty() ? tr("Choose an exercise in the Exercises tab, or drop a LilyPond file here.") : _message);
		return;
	}
	painter.setRenderHint(QPainter::Antialiasing);
	painter.drawPixmap(QPointF(_left, getMargin()-verticalScrollBar()->value()), _page);
	if (_bFullScreen && !_number.isEmpty()) // Beside the title
	{
		QFont numberFont = painter.font();
		numberFont.setPixelSize(NUMBER_HEIGHT);
		painter.setFont(numberFont);
		painter.setPen(QColor(110, 110, 110));
		painter.drawText(QPointF(2*SMALL_MARGIN, SMALL_MARGIN+NUMBER_HEIGHT-verticalScrollBar()->value()), _number);
	}

	// The last repetition
	const Score& score = _pPlayer->getScore();
	const std::vector<Score::Note>& notes = score.getNotes();
	const std::vector<ScoreMatcher::Result>& results = _pPlayer->getLastResults();
	const bool bPlaying = _pPlayer->isPlaying();
	if (bPlaying && _pPlayer->isPractice())
	{
		const ExerciseTake& take = _pPlayer->getTake();
		std::set<int> bars; // Only once: a bar can be repeated
		for (int measure=take.firstMeasure; measure<=take.lastMeasure; ++measure)
		{
			const double begin = std::max(0., score.getMeasures()[measure].begin);
			bars.insert(ExerciseReport::getBar(score, score.getDrawnMoment(begin+10*EPSILON)));
		}
		const bool bWhole = take.firstMeasure==0 && take.lastMeasure==score.getMeasureCount()-1;
		const bool bOnce = _bRehearsed && _pPlayer->getPassCount()!=0;
		// Not everything until the end. With a D.C. the first bar is not always the first one of the drawing
		if (!bWhole && !bOnce && (_firstBar<0 || _lastBar>=0 || ExerciseReport::findPassage(score, _firstBar, -1).first!=take.firstMeasure))
		{
			for (const int bar : bars) {drawBars(painter, bar, bar, COLOR_PRACTICE);}
		}
	}
	else if (!bPlaying && _bReport && _pReport->getReport().firstWorkBar>=0 && !_pReport->getReport().isShortPractice())
	{
		drawBars(painter, _pReport->getReport().firstWorkBar, _pReport->getReport().lastWorkBar, COLOR_WORK);
	}
	if (results.size()==notes.size() && (_bLiveColors || !bPlaying))
	{
		// A note can be played several times in the same score: the last one wins while playing, then the errors must be visible
		std::map<std::pair<int, int>, std::pair<ScoreMatcher::Status, size_t>> statuses; // By drawn note and repeat
		for (size_t i=0; i<notes.size(); ++i)
		{
			const ScoreMatcher::Status status = results[i].status;
			if (status!=ScoreMatcher::PENDING && notes[i].padType!=Pad::UNKNOWN && i<_places.size() && !_places[i].rect.isEmpty())
			{
				const auto it = statuses.insert(std::make_pair(std::make_pair(notes[i].index, _places[i].repeat), std::make_pair(status, i)));
				if (!it.second && ((bPlaying && !notes[i].bSecond) || status!=ScoreMatcher::RIGHT)) // Both hits of a double stroke must be right
				{
					it.first->second.first = status;
				}
			}
		}
		for (const auto& played : statuses)
		{
			const ScoreMatcher::Status status = played.second.first;
			const QRectF& rect = toView(_places[played.second.second].rect);
			if (rect.intersects(viewport()->rect()))
			{
				QColor halo = getColor(status);
				painter.setPen(Qt::NoPen);
				if (played.first.second!=0)
				{
					painter.setBrush(halo);
					painter.drawEllipse(rect);
					continue;
				}
				halo.setAlpha(status==ScoreMatcher::RIGHT ? 40 : 90);
				painter.setBrush(halo);
				const double radius = std::max(rect.width(), rect.height())*0.9;
				painter.drawEllipse(rect.center(), radius, radius);
				painter.drawPixmap(rect.topLeft(), getColoredNote(played.first.first, status));
			}
		}
		drawRestHits(painter);
	}

	if (!bPlaying)
	{
		drawSelection(painter);
		if (!_hint.isEmpty())
		{
			painter.setFont(_pReport->font());
			const QSizeF size(painter.fontMetrics().horizontalAdvance(_hint)+2*SMALL_MARGIN, painter.fontMetrics().height()+SMALL_MARGIN);
			const QRectF rect(QPointF(viewport()->width()-size.width()-SMALL_MARGIN, viewport()->height()-size.height()-SMALL_MARGIN), size);
			painter.setPen(Qt::NoPen);
			painter.setBrush(QColor(60, 60, 60, 210));
			painter.drawRoundedRect(rect, 5, 5);
			painter.setPen(Qt::white);
			painter.drawText(rect, Qt::AlignCenter, _hint);
		}
		return;
	}
	const ExercisePlayer::Position position = _pPlayer->getPosition();
	const QLineF line = getPlayedCursor(position.moment);
	if (line.isNull())
	{
		return;
	}
	const QRectF cursor = toView(QRectF(line.p1(), line.p2()));
	painter.setPen(QPen(COLOR_CURSOR, 3, Qt::SolidLine, Qt::RoundCap));
	painter.setOpacity(position.count>0 ? 0.4 : 0.8);
	painter.drawLine(cursor.topLeft(), cursor.bottomLeft());
	painter.setOpacity(1);
	drawCounters(painter, cursor, position);
	if (position.count>0) // Backwards: 4, 3, 2, 1
	{
		QFont font = painter.font();
		font.setPixelSize(64);
		font.setBold(true);
		QRectF circle(0, 0, 100, 100);
		circle.moveCenter(QPointF(viewport()->width()/2., std::clamp(cursor.center().y(), 60., std::max(60., viewport()->height()-60.))));
		painter.setPen(Qt::NoPen);
		painter.setBrush(COLOR_CURSOR);
		painter.drawEllipse(circle);
		QPainterPath number; // Centered on its drawing: a line of text has some space for other letters
		number.addText(0, 0, font, QString::number(position.count));
		number.translate(circle.center()-number.boundingRect().center());
		painter.fillPath(number, Qt::white);
	}
}

/**
 * Above the cursor: the user looks there. With both counters, the one of the exercise has no color.
 */
void ScoreView::drawCounters(QPainter& rPainter, const QRectF& cursor, const ExercisePlayer::Position& position) const
{
	const std::pair<QString, QString>& counters = getCounters(position);
	const bool bBoth = !counters.first.isEmpty() && !counters.second.isEmpty();
	QFont font = rPainter.font();
	font.setPixelSize(COUNTER_HEIGHT*7/10);
	font.setBold(true);
	const QFontMetrics metrics(font);
	const auto getWidth = [&metrics](const QString& text) {return text.isEmpty() ? 0 : metrics.horizontalAdvance(text)+COUNTER_HEIGHT*2/3;};
	const int firstWidth = getWidth(counters.first);
	const int width = firstWidth+getWidth(counters.second);
	if (width==0)
	{
		return;
	}
	const double left = std::clamp(cursor.left()-width/2., 0., std::max(0., double(viewport()->width()-width)));
	QRectF rect(left, std::max(1., cursor.top()-COUNTER_HEIGHT), firstWidth, COUNTER_HEIGHT);
	rPainter.save();
	rPainter.setFont(font);
	for (const bool bExercise : {true, false})
	{
		const QString& text = bExercise ? counters.first : counters.second;
		if (!text.isEmpty())
		{
			const bool bPlain = bBoth && bExercise;
			rect.setWidth(getWidth(text));
			rPainter.setPen(QPen(COLOR_CURSOR, 1.5));
			rPainter.setBrush(bPlain ? QColor(Qt::white) : COLOR_CURSOR);
			rPainter.drawRoundedRect(rect, 5, 5);
			rPainter.setPen(bPlain ? COLOR_CURSOR : QColor(Qt::white));
			CenteredText::draw(rPainter, rect, text);
			rect.moveLeft(rect.right());
		}
	}
	rPainter.restore();
}

void ScoreView::showSystem(int system)
{
	if (system<0 || system==_lastSystem)
	{
		return;
	}
	_lastSystem = system;

	// The next line is also visible: the user reads in advance
	const QRectF& current = toView(_systems[system].staff.adjusted(0, -2*CURSOR_MARGIN, 0, 2*CURSOR_MARGIN));
	const QRectF& next = toView(_systems[std::min(system+1, int(_systems.size())-1)].staff.adjusted(0, 0, 0, 2*CURSOR_MARGIN));
	if (current.top()<0 || next.bottom()>viewport()->height())
	{
		const double title = system>0 ? current.top()-toView(_systems[system].staff).top() : 0; // The name of the section can be above
		verticalScrollBar()->setValue(verticalScrollBar()->value()+int(current.top()+title/4)-getPadding());
	}
}

QString ScoreView::getToolTip(const QPoint& position) const
{
	const std::vector<Score::Note>& notes = _pPlayer->getScore().getNotes();
	const std::vector<ScoreMatcher::Result>& results = _pPlayer->getLastResults();
	QStringList lines;
	for (const ExercisePlayer::RestHit& restHit : _pPlayer->getLastRestHits())
	{
		if (getRestHitRect(restHit).adjusted(-3, -3, 3, 3).contains(position))
		{
			const ScoreMatcher::Hit& hit = _pPlayer->getHits()[restHit.hit];
			lines << tr("%1: a hit on a rest, nothing is written here (velocity %2)").arg(Pad::DICT_NAMES[hit.padType]).arg(hit.velocity);
		}
	}
	for (size_t i=0; i<notes.size() && _pRenderer; ++i)
	{
		if (!getNoteRect(int(i)).adjusted(-3, -3, 3, 3).contains(position) || getNoteRect(int(i)).isEmpty())
		{
			continue;
		}
		if (notes[i].padType==Pad::UNKNOWN)
		{
			return tr("Not on the drum kit: this note is ignored");
		}
		if (results.size()!=notes.size() || results[i].status==ScoreMatcher::PENDING)
		{
			return notes[i].sound==DrumSound::NORMAL ? Pad::DICT_NAMES[notes[i].padType] : DrumSound::getName(notes[i].sound, notes[i].padType);
		}

		const ScoreMatcher::Result& result = results[i];
		const std::vector<ScoreMatcher::Hit>& hits = _pPlayer->getHits();
		const int velocity = result.hit>=0 && result.hit<int(hits.size()) ? hits[result.hit].velocity : 0;
		QString text;
		switch (result.status)
		{
		case ScoreMatcher::MISSING:
			text = tr("%1: no hit").arg(Pad::DICT_NAMES[notes[i].padType]);
			break;
		case ScoreMatcher::WRONG_PAD:
			text = tr("%1: another pad was hit").arg(Pad::DICT_NAMES[notes[i].padType]);
			break;
		case ScoreMatcher::REMOVED:
			text = tr("%1: the hit was removed by the settings").arg(Pad::DICT_NAMES[notes[i].padType]);
			break;
		case ScoreMatcher::WRONG_HIHAT:
			text = tr("%1 instead of %2").arg(result.hit>=0 && result.hit<int(hits.size()) ? ScoreMatcher::getHiHatName(hits[result.hit].hiHat) : tr("Wrong state"),
					ScoreMatcher::getHiHatName(notes[i].hiHat));
			break;
		case ScoreMatcher::WRONG_SOUND:
			text = tr("%1: hit %2").arg(DrumSound::getName(notes[i].sound, notes[i].padType), DrumSound::getPlaceText(hits[result.hit].sound, notes[i].padType));
			break;
		case ScoreMatcher::TOO_LOUD:
			text = tr("%1: too loud for a ghost note (velocity %2, less than %3 is expected)").arg(Pad::DICT_NAMES[notes[i].padType]).arg(velocity).arg(_pPlayer->getForceCheck().ghostLimit);
			break;
		case ScoreMatcher::TOO_SOFT:
			text = tr("%1: not loud enough for an accent (velocity %2, %3 % more than the hits around is expected)").arg(Pad::DICT_NAMES[notes[i].padType]).arg(velocity)
				.arg(_pPlayer->getForceCheck().accentPercent);
			break;
		default:
			text = Pad::DICT_NAMES[notes[i].padType];
			break;
		}
		if (result.hit>=0)
		{
			const int difference = qRound(result.difference);
			text += difference==0 ? tr(", on time") : difference>0 ? tr(", %1 ms late").arg(difference) : tr(", %1 ms early").arg(-difference);
		}
		lines << text;
	}
	return lines.join('\n');
}

bool ScoreView::viewportEvent(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
		QString text = getToolTip(pHelp->pos());
		const int bar = getBarAt(pHelp->pos());
		if (text.isEmpty() && bar>=0)
		{
			text = tr("Click: begin at bar %1.\nThen Shift+click on another bar: play only this passage.\nClick again on the first bar: the whole score.").arg(ExerciseReport::getBarNumber(_pPlayer->getScore(), bar));
		}
		QToolTip::showText(pHelp->globalPos(), text, viewport());
		return true;
	}
	if (pEvent->type()==QEvent::Leave)
	{
		setHoveredBar(-1);
	}
	return QAbstractScrollArea::viewportEvent(pEvent);
}

void ScoreView::print(QPrinter& rPrinter) const
{
	if (!_pRenderer || _systems.empty())
	{
		return;
	}

	QPainter painter(&rPrinter);
	const QRectF page(QPointF(0, 0), rPrinter.pageRect(QPrinter::DevicePixel).size());
	const QRectF& viewBox = _pRenderer->viewBoxF();
	const double scale = page.width()/viewBox.width();
	const Score& score = _pPlayer->getScore();
	const QString title = score.bDrawnTexts ? QString() : score.title;
	const QString instructions = score.bDrawnTexts ? QString() : score.instructions;

	QFont font = painter.font();
	double y = 0;
	font.setPointSize(16);
	font.setBold(true);
	painter.setFont(font);
	QRectF used;
	painter.drawText(page, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, title, &used);
	y = title.isEmpty() ? 0 : used.bottom();
	font.setPointSize(10);
	font.setBold(false);
	painter.setFont(font);
	if (!instructions.isEmpty())
	{
		painter.drawText(page.adjusted(0, y, 0, 0), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, instructions, &used);
		y = used.bottom();
	}
	y += 2*scale;

	// Never cut in a line
	std::vector<double> cuts(1, viewBox.top());
	for (size_t i=1; i<_systems.size(); ++i)
	{
		cuts.push_back((_systems[i-1].staff.bottom()+_systems[i].staff.top())/2);
	}
	cuts.push_back(viewBox.bottom());
	size_t first = 0;
	while (first+1<cuts.size())
	{
		size_t last = first+1;
		while (last+1<cuts.size() && y+(cuts[last+1]-cuts[first])*scale<=page.height()) {++last;}
		painter.save();
		painter.setClipRect(QRectF(0, y, page.width(), (cuts[last]-cuts[first])*scale));
		_pRenderer->render(&painter, QRectF(0, y-(cuts[first]-viewBox.top())*scale, page.width(), viewBox.height()*scale));
		painter.restore();
		first = last;
		y = 0;
		if (first+1<cuts.size())
		{
			rPrinter.newPage();
		}
	}
}
