#pragma once

#include <QString>

// Whether the book file arrived recently. The database doesn't keep that date, so the file's is used.
bool recentlyDownloaded(const QString &contentId);
