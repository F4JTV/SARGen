// SPDX-License-Identifier: GPL-3.0-or-later
#include "PlotItem.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPointF>

#include <algorithm>
#include <cmath>

namespace sargen {

PlotItem::PlotItem(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    connect(this, &PlotItem::changed, this, [this] { update(); });
}

void PlotItem::setPoints(const QVariantList &points)
{
    m_points = points;
    emit changed();
}

namespace {
QString tickLabel(double v, double span)
{
    const int decimals = span >= 50 ? 0 : span >= 5 ? 1 : 2;
    return QString::number(v, 'f', decimals);
}
} // namespace

void PlotItem::paint(QPainter *p)
{
    const QRectF all(0, 0, width(), height());
    if (all.width() < 40 || all.height() < 30)
        return;

    QFont font = p->font();
    font.setPixelSize(m_labelPixelSize);
    p->setFont(font);
    const QFontMetrics fm(font);

    const double left = fm.horizontalAdvance(QStringLiteral("00000")) + 8;
    const double bottom = fm.height() + 8;
    const QRectF plot(left, 6, all.width() - left - 10, all.height() - bottom - 10);
    const double xSpan = (m_xMax - m_xMin) == 0 ? 1 : (m_xMax - m_xMin);
    const double ySpan = (m_yMax - m_yMin) == 0 ? 1 : (m_yMax - m_yMin);

    auto mapX = [&](double x) { return plot.left() + (x - m_xMin) / xSpan * plot.width(); };
    auto mapY = [&](double y) { return plot.bottom() - (y - m_yMin) / ySpan * plot.height(); };

    // Grid + labels
    p->setPen(QPen(m_gridColor, 1));
    for (int i = 0; i <= m_yTicks; ++i) {
        const double v = m_yMin + ySpan * i / std::max(1, m_yTicks);
        const double y = mapY(v);
        p->setPen(QPen(m_gridColor, 1));
        p->drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p->setPen(m_labelColor);
        p->drawText(QRectF(0, y - fm.height() / 2.0, left - 6, fm.height()),
                    Qt::AlignRight | Qt::AlignVCenter, tickLabel(v, ySpan));
    }
    for (int i = 0; i <= m_xTicks; ++i) {
        const double v = m_xMin + xSpan * i / std::max(1, m_xTicks);
        const double x = mapX(v);
        p->setPen(QPen(m_gridColor, 1));
        p->drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        p->setPen(m_labelColor);
        p->drawText(QRectF(x - 40, plot.bottom() + 4, 80, fm.height()), Qt::AlignHCenter | Qt::AlignTop,
                    tickLabel(v, xSpan));
    }
    p->setPen(m_labelColor);
    if (!m_yUnit.isEmpty())
        p->drawText(QRectF(plot.left() + 4, plot.top(), plot.width(), fm.height()),
                    Qt::AlignLeft | Qt::AlignTop, m_yUnit);
    if (!m_xUnit.isEmpty())
        p->drawText(QRectF(plot.left(), plot.bottom() - fm.height() - 2, plot.width() - 4, fm.height()),
                    Qt::AlignRight | Qt::AlignBottom, m_xUnit);

    if (m_points.size() < 2)
        return;

    QPainterPath path;
    bool first = true;
    QPointF firstPt, lastPt;
    for (const QVariant &v : m_points) {
        const QPointF pt = v.toPointF();
        const QPointF mapped(mapX(pt.x()), mapY(pt.y()));
        if (first) {
            path.moveTo(mapped);
            firstPt = mapped;
            first = false;
        } else {
            path.lineTo(mapped);
        }
        lastPt = mapped;
    }
    p->save();
    p->setClipRect(plot.adjusted(-2, -2, 2, 2));
    if (m_fillColor.alpha() > 0) {
        QPainterPath fill = path;
        fill.lineTo(lastPt.x(), plot.bottom());
        fill.lineTo(firstPt.x(), plot.bottom());
        fill.closeSubpath();
        p->fillPath(fill, m_fillColor);
    }
    p->setPen(QPen(m_lineColor, m_lineWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPath(path);
    p->restore();
}

} // namespace sargen
