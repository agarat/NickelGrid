// Runs the real cell, view and text code on a PC with stand-ins for Nickel's widgets
#include <QtWidgets>

#include <utime.h>

#include "cell.h"
#include "mode.h"
#include "nickel.h"
#include "recent.h"
#include "text.h"

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { ++failures; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); } } while (0)

static QRect wholeWidget(const QWidget *widget) { return widget->rect(); }
QRect (*PixmapView__calculateTargetRect)(const QWidget *) = wholeWidget;
QRect (*VolumePackCoverView__calculateTargetRect)(const QWidget *) = wholeWidget;

// Screen size seen by cell.cc
extern QSize testScreen;
QSize testScreen(1072, 1448);

class GridViewItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit GridViewItemWidget(QWidget *page) : QWidget(page) {
        for (const char *name : {"cover", "caption", "menuActions"}) {
            QLabel *label = new QLabel(this);
            label->setObjectName(name);
            label->setFixedSize(200, 300);
        }
    }
    QSize coverSize() { return findChild<QWidget *>("cover")->size(); }
};

static void writeView(const char *text) {
    QFile file(NICKELGRID_DIR "/view");
    file.open(QIODevice::WriteOnly);
    file.write(text);
}

static void testViews() {
    QFile::remove(NICKELGRID_DIR "/view");
    CHECK(ModeFile::read() == Mode::Large);  // a fresh install works without NickelMenu
    writeView("compact\n");
    CHECK(ModeFile::read() == Mode::Compact);
    writeView("original\n");
    CHECK(ModeFile::read() == Mode::Original);
    writeView("large\n");
    CHECK(ModeFile::read() == Mode::Large);
    writeView("something else");
    CHECK(ModeFile::read() == Mode::Original);
}

static void testCrashRecovery() {
    QFile::remove(NICKELGRID_DIR "/view");
    ModeFile::recover();
    CHECK(ModeFile::read() == Mode::Large);
    QFile marker(NICKELGRID_DIR "/trial");
    marker.open(QIODevice::WriteOnly);
    marker.close();
    ModeFile::recover();
    CHECK(ModeFile::read() == Mode::Original);
    CHECK(!marker.exists());
}

// The menu shipped for NickelMenu must write views the mod understands
static void testMenu() {
    QFile menu("../res/menu");
    CHECK(menu.open(QIODevice::ReadOnly));
    QRegExp command("cmd_output:\\d+:quiet:(echo \\w+ > \\S+)");
    QList<Mode> found;
    for (const QByteArray &line : menu.readAll().split('\n'))
        if (command.indexIn(QString::fromUtf8(line)) >= 0) {
            QString shell = command.cap(1);
            CHECK(shell.contains("/mnt/onboard/.adds/NickelGrid/view"));
            shell.replace("/mnt/onboard/.adds/NickelGrid", NICKELGRID_DIR);
            CHECK(system(qPrintable(shell)) == 0);
            found << ModeFile::read();
        }
    CHECK((found == QList<Mode>{Mode::Large, Mode::Compact, Mode::Original}));
}

static void testTexts() {
    QLocale::setDefault(QLocale("es_ES"));
    CHECK(Text::newBook() == "Nuevo");
    CHECK(Text::unfinished() == "Sin terminar");
    QLocale::setDefault(QLocale("en_US"));
    CHECK(Text::newBook() == "New");
    CHECK(Text::unfinished() == "Unfinished");
    QLocale::setDefault(QLocale("fr_FR"));
    CHECK(Text::newBook() == "New");
}

static bool isNewWithAge(int hours) {
    QString path = NICKELGRID_DIR "/book ñ.epub";
    QFile file(path);
    file.open(QIODevice::WriteOnly);
    file.close();
    time_t when = time(nullptr) - hours * 3600;
    utimbuf times = {when, when};
    utime(QFile::encodeName(path).constData(), &times);
    return recentlyDownloaded(QUrl::fromLocalFile(path).toString());
}

static void testNewBooks() {
    CHECK(isNewWithAge(0));
    CHECK(isNewWithAge(29 * 24));
    CHECK(!isNewWithAge(40 * 24));
    // After a restart the Kobo reads FAT dates as UTC: a book that just arrived can be hours in the future
    CHECK(isNewWithAge(-24));
    CHECK(!isNewWithAge(-3 * 24));
    CHECK(!recentlyDownloaded(""));
    CHECK(!recentlyDownloaded("file:///missing.epub"));
}

static QSize coverOn(const QSize &screen, int cells) {
    testScreen = screen;
    QWidget page;
    QList<GridViewItemWidget *> widgets;
    for (int i = 0; i < cells; ++i)
        widgets << new GridViewItemWidget(&page);
    Cell::updateBook(widgets[0], "12% Read", false, false);
    return widgets[0]->coverSize();
}

static void testSizes() {
    writeView("large");
    CHECK(coverOn(QSize(1072, 1448), 6) == QSize(288, 432));
    CHECK(coverOn(QSize(536, 724), 6) == QSize(144, 216));
    // Wider screens (Libra) and landscape are limited by their height: two rows must still fit
    CHECK(coverOn(QSize(1264, 1680), 6).height() <= 432 * 1680 / 1448 + 1);
    CHECK(coverOn(QSize(1680, 1264), 6).height() <= 432 * 1264 / 1448 + 1);
    writeView("compact");
    CHECK(coverOn(QSize(1072, 1448), 12) == QSize(199, 298));
    writeView("original");
    CHECK(coverOn(QSize(1072, 1448), 8) == QSize(200, 300));
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QDir().mkpath(NICKELGRID_DIR);
    testViews();
    testCrashRecovery();
    testMenu();
    testTexts();
    testSizes();
    testNewBooks();
    fprintf(stderr, failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures ? 1 : 0;
}
#include "grid_test.moc"
