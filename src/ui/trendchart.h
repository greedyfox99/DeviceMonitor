#ifndef TRENDCHART_H
#define TRENDCHART_H

#include <QList>
#include <QWidget>

class TrendChart : public QWidget
{
    Q_OBJECT
public:
    explicit TrendChart(const QString &title, const QString &unit, QWidget *parent = nullptr);
    void appendValue(double value);
    void clearValues();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString chartTitle;
    QString chartUnit;
    QList<double> values;
};

#endif
