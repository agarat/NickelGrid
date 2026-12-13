#include <QDateTime>
#include <QFileInfo>
#include <QUrl>

#include "recent.h"

#ifndef KEPUB_DIR
#define KEPUB_DIR "/mnt/onboard/.kobo/kepub/"
#endif

static const int NEW_DAYS = 30;

bool recentlyDownloaded(const QString &contentId) {
    if (contentId.isEmpty())
        return false;
    QFileInfo file(contentId.startsWith("file:") ? QUrl(contentId).toLocalFile() : KEPUB_DIR + contentId);
    if (!file.isFile())
        return false;
    qint64 days = file.lastModified().daysTo(QDateTime::currentDateTime());
    return days >= 0 && days <= NEW_DAYS;
}
