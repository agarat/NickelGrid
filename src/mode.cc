#include <QCoreApplication>
#include <QFile>
#include <QTimer>

#include <unistd.h>

#include <NickelHook.h>

#include "mode.h"

static const char *MODE_PATH  = NICKELGRID_DIR "/view";
static const char *TRIAL_PATH = NICKELGRID_DIR "/trial";
static const int   TRIAL_MS   = 20000;

static bool writeFile(const char *path, const QByteArray &text) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(text) != text.size() || !file.flush())
        return false;
    return fsync(file.handle()) == 0;
}

Mode ModeFile::read() {
    QFile file(MODE_PATH);
    if (!file.open(QIODevice::ReadOnly))
        return Mode::Large;  // nothing chosen yet
    QByteArray text = file.readAll().trimmed();
    return text == "large" ? Mode::Large : text == "compact" ? Mode::Compact : Mode::Original;
}

void ModeFile::recover() {
    if (!QFile::exists(TRIAL_PATH))
        return;
    nh_log("Nickel did not survive showing the library last time: back to the original view");
    if (writeFile(MODE_PATH, "original\n"))
        QFile::remove(TRIAL_PATH);
}

void ModeFile::guardFirstUse() {
    static bool done = false;
    if (done)
        return;
    done = true;
    writeFile(TRIAL_PATH, "1\n");
    QTimer *timer = new QTimer(qApp);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, [] { QFile::remove(TRIAL_PATH); });
    timer->start(TRIAL_MS);
}

void ModeFile::remove() {
    QFile::remove(MODE_PATH);
    QFile::remove(TRIAL_PATH);
}
