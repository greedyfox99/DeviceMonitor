#include "trendchart.h"

#include <algorithm>
#include <QPainter>
#include <QPainterPath>

TrendChart::TrendChart(const QString &title, const QString &unit, QWidget *parent)
    : QWidget(parent), chartTitle(title), chartUnit(unit)
{
    setMinimumHeight(190);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void TrendChart::appendValue(double value)
{
    values.append(value);
    while (values.size() > 60)
        values.removeFirst();
    update();
}

void TrendChart::clearValues()
{
    values.clear();
    update();
}

void TrendChart::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#101a2b"));

    const QRect plot = rect().adjusted(46, 32, -18, -30);
    painter.setPen(QColor("#dbeafe"));
    painter.drawText(14, 22, chartTitle + "  (" + chartUnit + ")");
    painter.setPen(QColor("#334155"));
    for (int i = 0; i <= 4; ++i) {
        const int y = plot.top() + plot.height() * i / 4;
        painter.drawLine(plot.left(), y, plot.right(), y);
    }
    painter.drawRect(plot);
    if (values.size() < 2)
        return;

    double minimum = *std::min_element(values.cbegin(), values.cend());
    double maximum = *std::max_element(values.cbegin(), values.cend());
    if (qFuzzyCompare(minimum, maximum)) {
        minimum -= 1.0;
        maximum += 1.0;
    }
    minimum -= (maximum - minimum) * 0.15;
    maximum += (maximum - minimum) * 0.15;

    QPainterPath path;
    for (int i = 0; i < values.size(); ++i) {
        const double x = plot.left() + plot.width() * i / double(values.size() - 1);
        const double y = plot.bottom() - (values[i] - minimum) / (maximum - minimum) * plot.height();
        if (i == 0)
            path.moveTo(x, y);
        else
            path.lineTo(x, y);
    }
    painter.setPen(QPen(QColor("#38bdf8"), 2));
    painter.drawPath(path);
    painter.setPen(QColor("#94a3b8"));
    painter.drawText(4, plot.top() + 5, QString::number(maximum, 'f', 1));
    painter.drawText(4, plot.bottom(), QString::number(minimum, 'f', 1));
}
