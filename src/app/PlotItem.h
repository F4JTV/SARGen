// SPDX-License-Identifier: GPL-3.0-or-later
// Minimal XY line plot for signal previews (QPainter, no JS).
#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QVariantList>

namespace sargen {

class PlotItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantList points READ points WRITE setPoints NOTIFY changed)
    Q_PROPERTY(double xMin MEMBER m_xMin NOTIFY changed)
    Q_PROPERTY(double xMax MEMBER m_xMax NOTIFY changed)
    Q_PROPERTY(double yMin MEMBER m_yMin NOTIFY changed)
    Q_PROPERTY(double yMax MEMBER m_yMax NOTIFY changed)
    Q_PROPERTY(int xTicks MEMBER m_xTicks NOTIFY changed)
    Q_PROPERTY(int yTicks MEMBER m_yTicks NOTIFY changed)
    Q_PROPERTY(QString xUnit MEMBER m_xUnit NOTIFY changed)
    Q_PROPERTY(QString yUnit MEMBER m_yUnit NOTIFY changed)
    Q_PROPERTY(QColor lineColor MEMBER m_lineColor NOTIFY changed)
    Q_PROPERTY(QColor fillColor MEMBER m_fillColor NOTIFY changed)
    Q_PROPERTY(QColor gridColor MEMBER m_gridColor NOTIFY changed)
    Q_PROPERTY(QColor labelColor MEMBER m_labelColor NOTIFY changed)
    Q_PROPERTY(double lineWidth MEMBER m_lineWidth NOTIFY changed)
    Q_PROPERTY(int labelPixelSize MEMBER m_labelPixelSize NOTIFY changed)

public:
    explicit PlotItem(QQuickItem *parent = nullptr);

    QVariantList points() const { return m_points; }
    void setPoints(const QVariantList &points);

    void paint(QPainter *painter) override;

signals:
    void changed();

private:
    QVariantList m_points;
    double m_xMin = 0, m_xMax = 1, m_yMin = 0, m_yMax = 1;
    int m_xTicks = 5, m_yTicks = 4;
    QString m_xUnit, m_yUnit;
    QColor m_lineColor{0xff, 0x7a, 0x1a};
    QColor m_fillColor{Qt::transparent};
    QColor m_gridColor{0x2a, 0x33, 0x40};
    QColor m_labelColor{0x8a, 0x97, 0xa8};
    double m_lineWidth = 2.0;
    int m_labelPixelSize = 11;
};

} // namespace sargen
