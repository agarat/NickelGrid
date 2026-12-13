#include <QEvent>
#include <QGuiApplication>
#include <QPainter>
#include <QRegExp>
#include <QScreen>

#include <NickelHook.h>

#include "cell.h"
#include "nickel.h"
#include "text.h"

static const char *CELL_NAME  = "NickelGridCell";

// Sizes on a 1072x1448 screen (Clara)
static const int ANY_HEIGHT = QWIDGETSIZE_MAX;
struct CellSize { QSize cover, cell; };
struct CellKind {
    const char *className, *cover, *text, *menu;
    CellSize large, compact;
};
static const CellKind BOOK = {"GridViewItemWidget", "cover", "caption", "menuActions",
                              {{288, 432}, {310, 493}}, {{199, 298}, {220, 328}}};
// The top tenth holds the stack lines, so the cover ends up the same size as a book's
static const CellKind SERIES = {"SeriesGridWidget", "seriesCoverPack", "hBooks", nullptr,
                                {{288, 480}, {300, ANY_HEIGHT}}, {{199, 331}, {220, ANY_HEIGHT}}};

static QSize screenSize() {
#ifdef NICKELGRID_SCREEN
    extern QSize NICKELGRID_SCREEN;
    return NICKELGRID_SCREEN;  // tests on a PC
#else
    return QGuiApplication::primaryScreen()->geometry().size();
#endif
}

// The tighter side rules, so every row fits on wider screens (Libra) and in landscape
static qreal scale() {
    return qMin(screenSize().width() / 1072.0, screenSize().height() / 1448.0);
}

static QSize scaled(const QSize &size) {
    return size * scale();
}

// ---- Badge ----

Badge::Badge(QWidget *cover, TargetRect targetRect) : QWidget(cover), targetRect(targetRect) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setStyleSheet("background: transparent; border: 0;");  // an inherited background would hide the cover
    setGeometry(cover->rect());
    show();
}

void Badge::setState(int newPercent, bool isFinished) {
    percent  = newPercent;
    finished = isFinished;
    text     = percent > 0 ? QString("%1 %").arg(percent) : QString();
    update();
}

void Badge::setText(const QString &newText) {
    percent  = 0;
    finished = false;
    text     = newText;
    update();
}

void Badge::paintEvent(QPaintEvent *) {
    if (!finished && text.isEmpty())
        return;
    // The cover can be smaller than its widget: badges stick to the cover itself
    QRect image = targetRect(parentWidget()) & rect();
    if (image.width() < 40 || image.height() < 40)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal unit = scale();

    if (finished) {
        QRectF circle(image.right() - 58 * unit, image.top() + 10 * unit, 48 * unit, 48 * unit);
        painter.setPen(QPen(Qt::white, 3 * unit));
        painter.setBrush(Qt::black);
        painter.drawEllipse(circle);
        painter.setPen(QPen(Qt::white, 4.5 * unit, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPointF check[] = {{circle.left() + 14 * unit, circle.top() + 25 * unit},
                           {circle.left() + 21 * unit, circle.top() + 32 * unit},
                           {circle.left() + 34 * unit, circle.top() + 17 * unit}};
        painter.drawPolyline(check, 3);
        return;
    }

    QFont font = painter.font();
    font.setPixelSize(qRound(26 * unit));
    font.setBold(true);
    painter.setFont(font);
    QRectF box(0, 0, QFontMetrics(font).width(text) + 24 * unit, 42 * unit);
    box.moveTopRight(QPointF(image.right() - 10 * unit, image.top() + 10 * unit));
    painter.setPen(QPen(Qt::white, 3 * unit));
    painter.setBrush(Qt::black);
    painter.drawRect(box);
    painter.drawText(box, Qt::AlignCenter, text);
    if (percent <= 0)
        return;

    painter.setRenderHint(QPainter::Antialiasing, false);
    QRect bar(image.left(), image.bottom() - qRound(11 * unit), image.width(), qRound(12 * unit));
    painter.fillRect(bar, Qt::black);
    QRect rest = bar.adjusted(2, 2, -2, -2);
    rest.setLeft(rest.left() + rest.width() * qMin(percent, 100) / 100);
    painter.fillRect(rest, Qt::white);
}

// ---- Cell ----

Cell::Cell(QWidget *widget, const CellKind &kind) : QObject(widget), kind(kind), widget(widget) {
    setObjectName(CELL_NAME);
    // Nickel's stylesheet sets sizes when applied: they can only be read and changed afterwards
    widget->ensurePolished();
    cover = widget->findChild<QWidget *>(kind.cover);
    QWidget *parts[] = {cover, widget->findChild<QWidget *>(kind.text), 
                        kind.menu ? widget->findChild<QWidget *>(kind.menu) : nullptr,
                        widget};
    for (int i = 0; i < 4; ++i) {
        if (!parts[i])
            continue;
        parts[i]->ensurePolished();
        original[i] = {parts[i], parts[i]->minimumSize(), parts[i]->maximumSize()};
        parts[i]->installEventFilter(this);
    }
}

Cell *Cell::of(QWidget *widget) {
    return static_cast<Cell *>(widget->findChild<QObject *>(CELL_NAME, Qt::FindDirectChildrenOnly));
}

int Cell::cellsInPage() const {
    int cells = 0;
    if (QWidget *page = widget->parentWidget())
        for (QObject *child : page->children())
            cells += !qstrcmp(child->metaObject()->className(), kind.className);
    return cells;
}

void Cell::apply() {
    if (!cover)
        return;
    active = true;
    // Based on the cells in the page, not the view: it may have changed since the page was built
    int cells = cellsInPage();
    const CellSize &size = cells == 6 ? kind.large : kind.compact;
    cover->setFixedSize(scaled(size.cover));
    if (cells == 6 || cells == 12) {
        widget->setFixedWidth(scaled(size.cell).width());
        widget->setMinimumHeight(size.cell.height() == ANY_HEIGHT ? 0 : scaled(size.cell).height());
        widget->setMaximumHeight(size.cell.height() == ANY_HEIGHT ? ANY_HEIGHT : scaled(size.cell).height());
    }
    // Zero height instead of hidden: the book menu uses their position to open
    for (int i = 1; i < 3; ++i)
        if (original[i].widget) {
            original[i].widget->setMinimumHeight(0);
            original[i].widget->setMaximumHeight(0);
        }
    if (!badge)
        badge = new Badge(cover, &kind == &SERIES ? VolumePackCoverView__calculateTargetRect
                                                : PixmapView__calculateTargetRect);
    badge->show();
}

void Cell::restore() {
    active = false;
    for (const Size &size : original)
        if (size.widget) {
            size.widget->setMinimumSize(size.min);
            size.widget->setMaximumSize(size.max);
        }
    if (badge)
        badge->hide();
}

bool Cell::eventFilter(QObject *object, QEvent *event) {
    if (active && object == cover && event->type() == QEvent::Resize && badge)
        badge->setGeometry(cover->rect());
    else if (active && event->type() == QEvent::StyleChange)
        apply();  // dark mode makes Nickel restore its own sizes, piece by piece
    return false;
}

// The cell resized for the chosen view, or null in the original view
Cell *Cell::dress(QWidget *widget, const CellKind &kind) {
    if (qstrcmp(widget->metaObject()->className(), kind.className))
        return nullptr;

    Cell *cell = of(widget);
    if (ModeFile::read() == Mode::Original) {
        if (cell && cell->active)
            cell->restore();
        return nullptr;
    }

    ModeFile::guardFirstUse();
    if (!cell)
        cell = new Cell(widget, kind);
    cell->apply();
    return cell->badge ? cell : nullptr;
}

void Cell::updateBook(QWidget *widget, const QString &status, bool finished, bool isNew) {
    Cell *cell = dress(widget, BOOK);
    if (!cell)
        return;
    QRegExp percent("(\\d+)\\s*%");
    if (isNew)
        cell->badge->setText(Text::newBook());
    else
        cell->badge->setState(percent.indexIn(status) >= 0 ? percent.cap(1).toInt() : 0, finished);
}

void Cell::updateSeries(QWidget *widget, int books) {
    if (Cell *cell = dress(widget, SERIES))
        cell->badge->setText(QString::number(books));
}
