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
#include "ChartView.h"

#include <QtCore/QLocale>
#include <QtGui/QHelpEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QToolTip>

#include <algorithm>

namespace
{
	const int PLOT_HEIGHT = 130;
	const int MAX_COLUMN_WIDTH = 24;
	const int SEGMENT_GAP = 2;			// Between two parts of a column, in the color of the background
	const int MARK_SIZE = 10;			// In the legend
	const int LEGEND_SPACING = 14;
	const int RIGHT_MARGIN = 10;
	const size_t MAX_DOTS = 16;			// More points: only the line and its last point
	const double END_RADIUS = 4.5;
	const double DOT_RADIUS = 2.5;
	const int TICK_COUNT = 4;
	const int REFERENCE_MARK = 22;		// Length of the dashed line beside its name

	double getNiceStep(double step)
	{
		if (!(step>0))
		{
			return 1;
		}
		const double power = std::pow(10., std::floor(std::log10(step)));
		const double factor = step/power;
		return (factor<=1.0001 ? 1 : factor<=2.0001 ? 2 : factor<=5.0001 ? 5 : 10)*power;
	}

	QFont getBold(QFont font)
	{
		font.setBold(true);
		return font;
	}
}

bool ChartView::Chart::isEmpty() const
{
	for (const Series& one : series)
	{
		for (const double value : one.values)
		{
			if (isValue(value) && (kind==LINES || value>0))
			{
				return false;
			}
		}
	}
	return true;
}

ChartView::ChartView(QWidget* pParent):QWidget(pParent)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	updateHeight();
}

QColor ChartView::getColor(int series, bool bDark)
{
	// Blue, orange, aqua, yellow: told apart by the color-blind too in lines and in columns, in this order
	static const char* const LIGHT[] = {"#257de0", "#f47230", "#00b894", "#f2a600"};
	static const char* const DARK[] = {"#338ced", "#e76624", "#00a888", "#d28e05"};
	const int index = std::max(0, series)%4;
	return QColor(bDark ? DARK[index] : LIGHT[index]);
}

QColor ChartView::getStateColor(State state)
{
	return state==GOOD ? QColor("#0aac23") : state==BAD ? QColor("#dc3c3d") : QColor();
}

QColor ChartView::getLevelColor(int level, bool bDark)
{
	static const char* const LIGHT[] = {"#e4e4e4", "#b6d5f8", "#6aabf1", "#257de0", "#0f4a96"};
	static const char* const DARK[] = {"#3a3a3a", "#1757ac", "#2370cd", "#338ced", "#84b9f3"};
	const int index = std::min(4, std::max(0, level));
	return QColor(bDark ? DARK[index] : LIGHT[index]);
}

void ChartView::setChart(const Chart& chart)
{
	_chart = chart;
	updateHeight();
	update();
}

QSize ChartView::sizeHint() const
{
	return QSize(320, height());
}

QSize ChartView::minimumSizeHint() const
{
	return QSize(160, height());
}

void ChartView::resizeEvent(QResizeEvent* pEvent)
{
	QWidget::resizeEvent(pEvent);
	updateHeight(); // The legend can need more lines
}

void ChartView::updateHeight()
{
	const int height = getHeaderHeight(width())+PLOT_HEIGHT+getLabelLineCount()*fontMetrics().height()+6;
	if (height!=this->height() || minimumHeight()!=height)
	{
		setFixedHeight(height);
	}
}

int ChartView::getLabelLineCount() const
{
	int count = 1;
	for (const QString& label : _chart.labels)
	{
		count = std::max(count, int(label.count('\n'))+1);
	}
	return count;
}

/// One mark and one text for each series, on as many lines as needed. Not for one series alone: the title says what it is
std::vector<ChartView::LegendItem> ChartView::getLegend(int width, int top) const
{
	std::vector<LegendItem> items;
	if (_chart.series.size()<2)
	{
		return items;
	}
	const QFontMetrics metrics = fontMetrics();
	int x = 0;
	int y = top;
	for (const Series& series : _chart.series)
	{
		LegendItem item;
		item.text = series.endLabel.isEmpty() ? series.name : tr("%1: %2").arg(series.name, series.endLabel);
		const int itemWidth = MARK_SIZE+5+metrics.horizontalAdvance(item.text);
		if (x>0 && x+itemWidth>width)
		{
			x = 0;
			y += metrics.height()+2;
		}
		item.rect = QRect(x, y, std::min(itemWidth, std::max(1, width)), metrics.height());
		items.push_back(item);
		x += itemWidth+LEGEND_SPACING;
	}
	return items;
}

int ChartView::getHeaderHeight(int width) const
{
	const int lineHeight = fontMetrics().height();
	int height = _chart.title.isEmpty() ? 0 : lineHeight+4;
	const std::vector<LegendItem> legend = getLegend(width, height);
	if (!legend.empty())
	{
		height = legend.back().rect.bottom()+1+4;
	}
	if (hasReferenceLabel())
	{
		height += lineHeight+4;
	}
	return height+lineHeight/2+2; // The highest number of the scale is above its line
}

/// The dashed line is named above the chart: beside the line, its name would be over the data
bool ChartView::hasReferenceLabel() const
{
	return _chart.kind==LINES && isValue(_chart.reference) && !_chart.referenceLabel.isEmpty();
}

ChartView::Scale ChartView::getScale() const
{
	double low = std::numeric_limits<double>::max();
	double high = std::numeric_limits<double>::lowest();
	const auto add = [&low, &high](double value)
	{
		low = std::min(low, value);
		high = std::max(high, value);
	};
	const size_t count = size_t(_chart.labels.size());
	if (_chart.kind==COLUMNS)
	{
		for (size_t i=0; i<count; ++i)
		{
			double sum = 0;
			for (const Series& series : _chart.series)
			{
				sum += i<series.values.size() && isValue(series.values[i]) ? std::max(0., series.values[i]) : 0;
			}
			add(sum);
		}
	}
	else
	{
		for (const Series& series : _chart.series)
		{
			for (const double value : series.values)
			{
				if (isValue(value))
				{
					add(value);
				}
			}
		}
	}
	if (isValue(_chart.reference))
	{
		add(_chart.reference);
	}
	Scale scale;
	if (low>high)
	{
		return scale;
	}
	if (_chart.bFromZero || _chart.kind==COLUMNS)
	{
		low = std::min(0., low);
	}
	if (high-low<=0)
	{
		// The same value everywhere: the scale is opened under it, it would be above 100 % otherwise
		if (high==0)
		{
			high = 1;
		}
		else
		{
			low = high-std::abs(high)/10;
		}
	}
	scale.step = getNiceStep((high-low)/TICK_COUNT);
	scale.low = std::floor(low/scale.step+1e-9)*scale.step;
	scale.high = std::ceil(high/scale.step-1e-9)*scale.step;
	if (scale.high<=scale.low)
	{
		scale.high = scale.low+scale.step;
	}
	scale.decimals = scale.step>=0.999 ? 0 : scale.step>=0.0999 ? 1 : 2;
	return scale;
}

QString ChartView::getTickText(const Scale& scale, double value, bool bUnit) const
{
	return QLocale().toString(value, 'f', scale.decimals)+(bUnit ? _chart.unit : QString());
}

QStringList ChartView::getTickTexts() const
{
	QStringList texts;
	if (_chart.isEmpty())
	{
		return texts;
	}
	const Scale scale = getScale();
	for (double value=scale.low; value<=scale.high+scale.step/2; value+=scale.step)
	{
		texts << getTickText(scale, value, value>=scale.high-scale.step/2);
	}
	return texts;
}

QRectF ChartView::getPlotRect() const
{
	const Scale scale = getScale();
	const QFontMetrics metrics = fontMetrics();
	const int left = std::max(metrics.horizontalAdvance(getTickText(scale, scale.high, true)), metrics.horizontalAdvance(getTickText(scale, scale.low, false)))+6;
	const int top = getHeaderHeight(width());
	return QRectF(left, top, std::max(10, width()-left-RIGHT_MARGIN), PLOT_HEIGHT);
}

int ChartView::getLabelAt(const QPoint& position) const
{
	const QRectF plot = getPlotRect();
	const int count = int(_chart.labels.size());
	if (count==0 || position.x()<plot.left() || position.x()>=plot.right() || position.y()<plot.top()-4 || position.y()>height())
	{
		return -1;
	}
	return std::min(count-1, int((position.x()-plot.left())*count/plot.width()));
}

bool ChartView::event(QEvent* pEvent)
{
	if (pEvent->type()==QEvent::ToolTip)
	{
		const QHelpEvent* pHelp = static_cast<QHelpEvent*>(pEvent);
		const QString tip = _chart.tips.value(getLabelAt(pHelp->pos()));
		if (tip.isEmpty())
		{
			QToolTip::hideText();
			pEvent->ignore();
		}
		else
		{
			QToolTip::showText(pHelp->globalPos(), tip, this);
		}
		return true;
	}
	return QWidget::event(pEvent);
}

void ChartView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	const QFontMetrics metrics = fontMetrics();
	const QColor surface = palette().color(QPalette::Window);
	const bool bDark = surface.lightness()<128;
	const QColor ink = palette().color(QPalette::WindowText);
	QColor secondary = ink;
	secondary.setAlpha(165);
	QColor grid = ink;
	grid.setAlpha(bDark ? 30 : 36);
	QColor axis = ink;
	axis.setAlpha(90);

	// Title and legend. The texts keep the color of the texts: the mark beside them says which series it is
	if (!_chart.title.isEmpty())
	{
		painter.setFont(getBold(font()));
		painter.setPen(ink);
		painter.drawText(QRect(0, 0, width(), metrics.height()+2), Qt::AlignLeft|Qt::AlignVCenter, QFontMetrics(painter.font()).elidedText(_chart.title, Qt::ElideRight, width()));
		painter.setFont(font());
	}
	const std::vector<LegendItem> legend = getLegend(width(), _chart.title.isEmpty() ? 0 : metrics.height()+4);
	for (size_t i=0; i<legend.size(); ++i)
	{
		const QRect& rect = legend[i].rect;
		painter.setPen(Qt::NoPen);
		painter.setBrush(getColor(i<_chart.series.size() && _chart.series[i].color>=0 ? _chart.series[i].color : int(i), bDark));
		if (_chart.kind==COLUMNS)
		{
			painter.drawRect(QRectF(rect.left(), rect.center().y()-MARK_SIZE/2., MARK_SIZE, MARK_SIZE));
		}
		else
		{
			painter.drawEllipse(QPointF(rect.left()+MARK_SIZE/2., rect.center().y()+0.5), MARK_SIZE/2.-0.5, MARK_SIZE/2.-0.5);
		}
		painter.setPen(secondary);
		painter.drawText(rect.adjusted(MARK_SIZE+5, 0, 0, 0), Qt::AlignLeft|Qt::AlignVCenter, metrics.elidedText(legend[i].text, Qt::ElideRight, rect.width()-MARK_SIZE-5));
	}

	if (hasReferenceLabel())
	{
		const int top = getHeaderHeight(width())-metrics.height()/2-2-metrics.height()-4;
		QPen pen(secondary, 1.5);
		pen.setDashPattern({4, 3});
		painter.setPen(pen);
		painter.drawLine(QPointF(0, top+metrics.height()/2.), QPointF(REFERENCE_MARK, top+metrics.height()/2.));
		painter.setPen(secondary);
		painter.drawText(QRect(REFERENCE_MARK+5, top, width()-REFERENCE_MARK-5, metrics.height()), Qt::AlignLeft|Qt::AlignVCenter, metrics.elidedText(_chart.referenceLabel, Qt::ElideRight, width()-REFERENCE_MARK-5));
	}

	const Scale scale = getScale();
	const QRectF plot = getPlotRect();
	const int count = int(_chart.labels.size());
	const auto getY = [&scale, &plot](double value) {return plot.bottom()-(value-scale.low)/(scale.high-scale.low)*plot.height();};
	const double slot = count>0 ? plot.width()/count : plot.width();
	const auto getX = [&plot, slot](int index) {return plot.left()+slot*(index+0.5);};

	// Scale: thin lines behind the data, and its numbers
	painter.setRenderHint(QPainter::Antialiasing, false);
	for (double value=scale.low; value<=scale.high+scale.step/2; value+=scale.step)
	{
		const int y = qRound(getY(value));
		const bool bBase = value<=scale.low+scale.step/2;
		painter.setPen(QPen(bBase ? axis : grid, 1));
		painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
		painter.setPen(secondary);
		painter.drawText(QRectF(0, y-metrics.height()/2., plot.left()-6, metrics.height()), Qt::AlignRight|Qt::AlignVCenter, getTickText(scale, value, value>=scale.high-scale.step/2));
	}
	if (_chart.separator>0 && _chart.separator<count)
	{
		const int x = qRound(plot.left()+slot*_chart.separator);
		painter.setPen(QPen(axis, 1));
		painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
	}

	// Labels of the axis: as many as there is room for, the last one always
	int maxWidth = 1;
	for (const QString& label : _chart.labels)
	{
		for (const QString& line : label.split('\n'))
		{
			maxWidth = std::max(maxWidth, metrics.horizontalAdvance(line));
		}
	}
	const int labelStep = std::max(1, int(std::ceil((maxWidth+6)/std::max(1., slot))));
	painter.setPen(secondary);
	for (int i=0; i<count; ++i)
	{
		if ((count-1-i)%labelStep==0 && !_chart.labels[i].isEmpty())
		{
			const double labelWidth = std::max<double>(slot*labelStep, maxWidth+2);
			const double left = std::min(std::max(0., getX(i)-labelWidth/2), width()-labelWidth);
			painter.drawText(QRectF(left, plot.bottom()+3, labelWidth, getLabelLineCount()*metrics.height()), Qt::AlignHCenter|Qt::AlignTop, _chart.labels[i]);
		}
	}
	painter.setRenderHint(QPainter::Antialiasing, true);

	if (_chart.kind==COLUMNS)
	{
		const double columnWidth = std::min<double>(MAX_COLUMN_WIDTH, std::max(2., slot*0.62));
		const double radius = std::min(3., columnWidth/2);
		for (int i=0; i<count; ++i)
		{
			// Which part is at the top: it has rounded corners
			int last = -1;
			for (size_t s=0; s<_chart.series.size(); ++s)
			{
				const std::vector<double>& values = _chart.series[s].values;
				last = size_t(i)<values.size() && isValue(values[i]) && values[i]>0 ? int(s) : last;
			}
			double sum = 0;
			bool bFirst = true;
			for (size_t s=0; s<_chart.series.size(); ++s)
			{
				const std::vector<double>& values = _chart.series[s].values;
				if (size_t(i)>=values.size() || !isValue(values[i]) || values[i]<=0)
				{
					continue;
				}
				const double bottom = getY(sum)-(bFirst ? 0 : SEGMENT_GAP);
				sum += values[i];
				const double top = std::min(getY(sum), bottom-1); // Something is always seen
				bFirst = false;
				const QRectF rect(getX(i)-columnWidth/2, top, columnWidth, bottom-top);
				painter.setPen(Qt::NoPen);
				painter.setBrush(getColor(_chart.series[s].color>=0 ? _chart.series[s].color : int(s), bDark));
				if (int(s)==last && rect.height()>radius)
				{
					QPainterPath path;
					path.moveTo(rect.bottomLeft());
					path.lineTo(rect.left(), rect.top()+radius);
					path.quadTo(rect.topLeft(), QPointF(rect.left()+radius, rect.top()));
					path.lineTo(rect.right()-radius, rect.top());
					path.quadTo(rect.topRight(), QPointF(rect.right(), rect.top()+radius));
					path.lineTo(rect.bottomRight());
					path.closeSubpath();
					painter.drawPath(path);
				}
				else
				{
					painter.drawRect(rect);
				}
			}
		}
		return;
	}

	// A dashed line for what is usual
	if (isValue(_chart.reference))
	{
		const double y = getY(_chart.reference);
		QPen pen(secondary, 1.5);
		pen.setDashPattern({4, 3});
		painter.setPen(pen);
		painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
	}

	for (size_t s=0; s<_chart.series.size(); ++s)
	{
		const Series& series = _chart.series[s];
		const QColor color = getColor(series.color>=0 ? series.color : int(s), bDark);
		std::vector<QPointF> points;
		for (int i=0; i<count && size_t(i)<series.values.size(); ++i)
		{
			if (isValue(series.values[i]))
			{
				points.push_back(QPointF(getX(i), getY(series.values[i])));
			}
		}
		if (points.empty())
		{
			continue;
		}
		painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		painter.setBrush(Qt::NoBrush);
		painter.drawPolyline(points.data(), int(points.size()));
		painter.setPen(Qt::NoPen);
		if (points.size()<=MAX_DOTS)
		{
			painter.setBrush(color);
			for (size_t i=0; i+1<points.size(); ++i)
			{
				painter.drawEllipse(points[i], DOT_RADIUS, DOT_RADIUS);
			}
		}

		// The last point, with a ring in the color of the background: it stays readable over the line
		const QPointF end = points.back();
		painter.setBrush(surface);
		painter.drawEllipse(end, END_RADIUS+2, END_RADIUS+2);
		painter.setBrush(series.endState==NORMAL ? color : getStateColor(series.endState));
		painter.drawEllipse(end, END_RADIUS, END_RADIUS);
		if (_chart.series.size()==1 && !series.endLabel.isEmpty())
		{
			painter.setFont(getBold(font()));
			const QFontMetrics boldMetrics(painter.font());
			const double textWidth = boldMetrics.horizontalAdvance(series.endLabel);
			const bool bAbove = end.y()-END_RADIUS-4-boldMetrics.height()>=plot.top()-boldMetrics.height()/2.;
			const double left = std::max(plot.left(), std::min(end.x()+END_RADIUS-textWidth, width()-textWidth));
			const QRectF rect(left, bAbove ? end.y()-END_RADIUS-4-boldMetrics.height() : end.y()+END_RADIUS+4, textWidth+1, boldMetrics.height());
			QColor back = surface; // The line can pass behind the text
			back.setAlpha(215);
			painter.setPen(Qt::NoPen);
			painter.setBrush(back);
			painter.drawRoundedRect(rect.adjusted(-3, 0, 3, 0), 3, 3);
			painter.setPen(ink);
			painter.drawText(rect, Qt::AlignLeft|Qt::AlignVCenter, series.endLabel);
			painter.setFont(font());
		}
	}
}
