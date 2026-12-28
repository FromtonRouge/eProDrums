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
#include "ExerciseReportView.h"
#include "Icons.h"

#include <QtCore/QXmlStreamReader>
#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtGui/QTextDocument>
#include <QtPrintSupport/QPrinter>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QToolTip>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
	const int MARGIN(16);				// Around the paper and in it, in pixels
	const int MAX_WIDTH(1300);			// Of the drawing
	const double MIN_LINES(3);			// Visible lines of the score on the full screen
	const int REFRESH_PERIOD(16);		// ms
	const double CLEF_WIDTH(9);			// In the unit of the drawing: a space of the staff
	const double CURSOR_MARGIN(3.5);	// Above and under the staff
	const double BAR_MARGIN(1.6);		// Before the first note of a bar
	const double EPSILON(1e-6);
	const double MAX_REPORT(0.62);		// Of the height
	const double LARGE_FONT(1.35);		// Read from the drum kit, on the full screen

	const QColor COLOR_CURSOR(30, 110, 230);
	const QColor COLOR_WORK(220, 30, 30, 45);		// Bars with the most errors
	const QColor COLOR_PRACTICE(30, 110, 230, 40);	// Bars being played
}

ScoreView::ScoreView(ExercisePlayer* pPlayer, QWidget* pParent): QAbstractScrollArea(pParent),
	_pPlayer(pPlayer),
	_pButton(new QPushButton(viewport())),
	_pAdd(new QFrame(this)),
	_bAdd(false),
	_pReport(new ExerciseReportView(this)),
	_bReport(false),
	_scale(1),
	_left(0),
	_top(0),
	_bLiveColors(true),
	_bFullScreen(false),
	_lastSystem(-1)
{
	setFrameShape(QFrame::NoFrame);
	_pButton->setObjectName("buttonScoreMessage");
	_pButton->hide();
	connect(_pButton, &QPushButton::clicked, this, &ScoreView::signalButton);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	_pAdd->setObjectName("frameAddToPack");
	_pAdd->setAutoFillBackground(true);
	QHBoxLayout* pAddLayout = new QHBoxLayout(_pAdd);
	pAddLayout->addWidget(new QLabel(tr("This score is not in the pack: its results are not recorded."), _pAdd), 1);
	QPushButton* pButtonAdd = new QPushButton(Icons::get(Icons::ADD), tr("Add to the Pack"), _pAdd);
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
	QFont reportFont = font();
	reportFont.setPointSizeF(font().pointSizeF()*(state ? LARGE_FONT : 1));
	_pReport->setFont(reportFont);
	updateReport();
	updateLayout();
}

void ScoreView::setMessage(const QString& text, const QString& button)
{
	_message = text;
	_pButton->setText(button);
	updateButton();
	viewport()->update();
}

void ScoreView::setReportVisible(bool state)
{
	_bReport = state;
	updateReport();
	const int bar = _pReport->getReport().firstWorkBar;
	if (state && bar>=0)
	{
		const Score& score = _pPlayer->getScore();
		_lastSystem = -1;
		showSystem(getSystem(std::max(0., score.getDrawnMeasures()[std::min(bar, int(score.getDrawnMeasures().size())-1)].begin)));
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
	const int reportWidth = width()-verticalScrollBar()->sizeHint().width();
	const int maxHeight = int(height()*MAX_REPORT);
	const int reportHeight = bVisible ? std::min(maxHeight, _pReport->updateHeight(reportWidth, maxHeight)) : 0;
	const int addHeight = _bAdd ? _pAdd->sizeHint().height() : 0;
	if (viewportMargins().bottom()!=reportHeight || viewportMargins().top()!=addHeight)
	{
		setViewportMargins(0, addHeight, 0, reportHeight);
	}
	_pAdd->setGeometry(0, 0, width(), addHeight);
	_pAdd->setVisible(_bAdd);
	_pReport->setGeometry(0, height()-reportHeight, reportWidth, reportHeight);
	_pReport->setVisible(bVisible);
}

void ScoreView::updateButton()
{
	_pButton->setVisible(!_pRenderer && !_pButton->text().isEmpty());
	_pButton->adjustSize();
	_pButton->move((viewport()->width()-_pButton->width())/2, viewport()->height()*2/3);
}

void ScoreView::onScoreChanged()
{
	_pRenderer.reset();
	if (!_pPlayer->getScore().isEmpty())
	{
		_pRenderer.reset(new QSvgRenderer(_pPlayer->getScore().getSvg()));
		_pRenderer->setAspectRatioMode(Qt::KeepAspectRatio);
	}
	readDrawing();
	updateLayout();
	verticalScrollBar()->setValue(0);
}

void ScoreView::onStateChanged()
{
	_lastSystem = -1;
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

void ScoreView::readDrawing()
{
	_notes.clear();
	_systems.clear();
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
			_systems.push_back(System{getBounds(id), 0, 0, std::vector<QPointF>()});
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

QLineF ScoreView::getCursor(double drawnMoment) const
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
		x += std::max(0., next->y()-previous.y())*std::clamp((drawnMoment-previous.x())/(next->x()-previous.x()), 0., 1.);
	}
	return QLineF(x, system.staff.top()-CURSOR_MARGIN, x, system.staff.bottom()+CURSOR_MARGIN);
}

void ScoreView::updateLayout()
{
	_page = QPixmap();
	_coloredNotes.clear();
	updateButton();
	const int viewWidth = viewport()->width();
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
	const int width = std::max(1, std::min(viewWidth-4*MARGIN, maxWidth));
	const int height = qCeil(viewBox.height()*width/viewBox.width());
	_scale = width/viewBox.width();
	_left = (viewWidth-width-2*MARGIN)/2;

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
	_top = 2*MARGIN+textHeight;

	const double ratio = devicePixelRatioF();
	_page = QPixmap(QSize(width+2*MARGIN, _top+height)*ratio);
	_page.setDevicePixelRatio(ratio);
	_page.fill(Qt::white);
	QPainter painter(&_page);
	painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
	painter.save();
	painter.translate(MARGIN, MARGIN);
	text.drawContents(&painter);
	painter.restore();
	_pRenderer->render(&painter, QRectF(MARGIN, _top, width, height));
	painter.end();

	verticalScrollBar()->setPageStep(viewport()->height());
	verticalScrollBar()->setSingleStep(40);
	verticalScrollBar()->setRange(0, std::max(0, _top+height+3*MARGIN-viewport()->height()));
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
	return QRectF((rect.topLeft()-origin)*_scale+QPointF(_left+MARGIN, MARGIN+_top-verticalScrollBar()->value()), rect.size()*_scale);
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

void ScoreView::drawBars(QPainter& rPainter, int firstBar, int lastBar, const QColor& color) const
{
	const std::vector<Score::Measure>& measures = _pPlayer->getScore().getDrawnMeasures();
	for (int bar=firstBar; bar<=lastBar && bar<int(measures.size()); ++bar)
	{
		const double begin = std::max(0., measures[bar].begin);
		const double end = measures[bar].begin+measures[bar].length;
		const int system = getSystem(begin+10*EPSILON);
		if (system<0)
		{
			continue;
		}
		const QLineF left = getCursor(begin);
		double right = _systems[system].staff.right();
		if (end<_systems[system].end-EPSILON) // The cursor is on the first note of the next bar
		{
			right = getCursor(end).x1()-BAR_MARGIN;
		}
		if (!left.isNull())
		{
			rPainter.fillRect(toView(QRectF(QPointF(left.x1()-BAR_MARGIN, left.y1()), QPointF(right, left.y2()))), color);
		}
	}
}

void ScoreView::paintEvent(QPaintEvent*)
{
	QPainter painter(viewport());
	painter.fillRect(viewport()->rect(), palette().color(QPalette::Mid));
	if (!_pRenderer || _page.isNull())
	{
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
	painter.drawPixmap(QPointF(_left, MARGIN-verticalScrollBar()->value()), _page);

	// The last repetition
	const Score& score = _pPlayer->getScore();
	const std::vector<Score::Note>& notes = score.getNotes();
	const std::vector<ScoreMatcher::Result>& results = _pPlayer->getLastResults();
	const bool bPlaying = _pPlayer->isPlaying();
	if (bPlaying && _pPlayer->isPractice())
	{
		const ExerciseTake& take = _pPlayer->getTake();
		for (int measure=take.firstMeasure; measure<=take.lastMeasure; ++measure)
		{
			const double begin = std::max(0., score.getMeasures()[measure].begin);
			const int bar = ExerciseReport::getBar(score, score.getDrawnMoment(begin+10*EPSILON));
			drawBars(painter, bar, bar, COLOR_PRACTICE);
		}
	}
	else if (!bPlaying && _bReport && _pReport->getReport().firstWorkBar>=0 && !_pReport->getReport().bPractice)
	{
		drawBars(painter, _pReport->getReport().firstWorkBar, _pReport->getReport().lastWorkBar, COLOR_WORK);
	}
	if (results.size()==notes.size() && (_bLiveColors || !bPlaying))
	{
		// A note can be played several times in the same score: the last one wins while playing, then the errors must be visible
		std::map<int, ScoreMatcher::Status> statuses;
		for (size_t i=0; i<notes.size(); ++i)
		{
			const ScoreMatcher::Status status = results[i].status;
			if (status!=ScoreMatcher::PENDING && notes[i].padType!=Pad::UNKNOWN)
			{
				const auto it = statuses.insert(std::make_pair(notes[i].index, status));
				if (!it.second && (bPlaying || status!=ScoreMatcher::RIGHT))
				{
					it.first->second = status;
				}
			}
		}
		for (const auto& status : statuses)
		{
			const auto it = _notes.find(status.first);
			if (it==_notes.end())
			{
				continue;
			}
			const QRectF& rect = toView(it->second);
			if (rect.intersects(viewport()->rect()))
			{
				QColor halo = getColor(status.second);
				halo.setAlpha(status.second==ScoreMatcher::RIGHT ? 40 : 90);
				painter.setPen(Qt::NoPen);
				painter.setBrush(halo);
				const double radius = std::max(rect.width(), rect.height())*0.9;
				painter.drawEllipse(rect.center(), radius, radius);
				painter.drawPixmap(rect.topLeft(), getColoredNote(status.first, status.second));
			}
		}
	}

	if (!bPlaying)
	{
		return;
	}
	const ExercisePlayer::Position position = _pPlayer->getPosition();
	const QLineF line = getCursor(score.getDrawnMoment(position.moment));
	if (line.isNull())
	{
		return;
	}
	const QRectF cursor = toView(QRectF(line.p1(), line.p2()));
	painter.setPen(QPen(COLOR_CURSOR, 3, Qt::SolidLine, Qt::RoundCap));
	painter.setOpacity(position.count>0 ? 0.4 : 0.8);
	painter.drawLine(cursor.topLeft(), cursor.bottomLeft());
	painter.setOpacity(1);
	if (position.count>0) // Backwards: 4, 3, 2, 1
	{
		QFont font = painter.font();
		font.setPixelSize(64);
		font.setBold(true);
		painter.setFont(font);
		QRectF circle(0, 0, 100, 100);
		circle.moveCenter(QPointF(viewport()->width()/2., std::clamp(cursor.center().y(), 60., std::max(60., viewport()->height()-60.))));
		painter.setPen(Qt::NoPen);
		painter.setBrush(COLOR_CURSOR);
		painter.drawEllipse(circle);
		painter.setPen(Qt::white);
		painter.drawText(circle, Qt::AlignCenter, QString::number(position.count));
	}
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
		verticalScrollBar()->setValue(verticalScrollBar()->value()+int(current.top())-MARGIN);
	}
}

QString ScoreView::getToolTip(const QPoint& position) const
{
	const std::vector<Score::Note>& notes = _pPlayer->getScore().getNotes();
	const std::vector<ScoreMatcher::Result>& results = _pPlayer->getLastResults();
	QStringList lines;
	for (size_t i=0; i<notes.size() && _pRenderer; ++i)
	{
		const auto it = _notes.find(notes[i].index);
		if (it==_notes.end() || !toView(it->second).adjusted(-3, -3, 3, 3).contains(position))
		{
			continue;
		}
		if (notes[i].padType==Pad::UNKNOWN)
		{
			return tr("Not on the drum kit: this note is ignored");
		}
		if (results.size()!=notes.size() || results[i].status==ScoreMatcher::PENDING)
		{
			return Pad::DICT_NAMES[notes[i].padType];
		}

		const ScoreMatcher::Result& result = results[i];
		const std::vector<ScoreMatcher::Hit>& hits = _pPlayer->getHits();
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
		QToolTip::showText(pHelp->globalPos(), getToolTip(pHelp->pos()), viewport());
		return true;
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
