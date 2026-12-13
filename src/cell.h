#pragma once

#include <QPointer>
#include <QSize>
#include <QWidget>

#include "mode.h"

// Drawn over the cover: progress, finished, "New" or number of books in the series. Ignores touches.
class Badge : public QWidget {
public:
    typedef QRect (*TargetRect)(const QWidget *cover);  // where Nickel draws the cover
    Badge(QWidget *cover, TargetRect targetRect);
    void setState(int percent, bool finished);
    void setText(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    TargetRect targetRect;
    QString text;
    int  percent  = 0;
    bool finished = false;
};

struct CellKind;

// A grid cell, book or series: large cover without text, or as Nickel made it
class Cell : public QObject {
public:
    static void updateBook(QWidget *widget, const QString &status, bool finished, bool isNew);
    static void updateSeries(QWidget *widget, int books);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    struct Size {
        QPointer<QWidget> widget;
        QSize min, max;
    };

    Cell(QWidget *widget, const CellKind &kind);
    static Cell *dress(QWidget *widget, const CellKind &kind);
    static Cell *of(QWidget *widget);
    int cellsInPage() const;
    void apply();
    void restore();

    const CellKind &kind;
    QWidget *widget;
    QPointer<QWidget> cover;
    QPointer<Badge>   badge;
    Size original[4];  // cover, status, three dots and the whole cell
    bool active = false;
};
