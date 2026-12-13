#include <QByteArray>
#include <QHash>
#include <QString>
#include <QVariant>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>

#include <NickelHook.h>

#include "series.h"

#ifndef KOBO_DATABASE
#define KOBO_DATABASE "/mnt/onboard/.kobo/KoboReader.sqlite"
#endif

static const char *CONNECTION = "NickelGrid";

static QHash<QString, QString> firstIds;  // series -> book
static bool loaded = false;

// SeriesNumber is text, but SeriesNumberFloat is 0 in store books. Number 0 is usually an omnibus.
static const char *QUERY =
    "SELECT SeriesID, ContentID FROM content "
    "WHERE ContentType = 6 AND BookID IS NULL AND ___UserID NOT IN ('', 'removed') AND SeriesID <> '' "
    "ORDER BY CAST(SeriesNumber AS REAL) <= 0, CAST(SeriesNumber AS REAL)";

static void load() {
    loaded = true;
    firstIds.clear();
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", CONNECTION);
        db.setDatabaseName(KOBO_DATABASE);
        db.setConnectOptions("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=500");
        if (!db.open()) {
            nh_log("series: could not open the database: %s", qPrintable(db.lastError().text()));
        } else {
            QSqlQuery query(db);
            query.setForwardOnly(true);
            if (!query.exec(QUERY))
                nh_log("series: query failed: %s", qPrintable(query.lastError().text()));
            while (query.next()) {
                QString series = query.value(0).toString();
                if (!firstIds.contains(series))
                    firstIds.insert(series, query.value(1).toString());
            }
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(CONNECTION);
}

void SeriesCovers::refresh() {
    loaded = false;
}

const Volume *SeriesCovers::firstBook(const Series *series) {
    // A Volume is two pointers: vtable and data
    static void *storage[2];
    static bool filled = false;

    if (!loaded)
        load();
    QString id = firstIds.value(QString::fromUtf8(Series__id(series)));
    if (id.isEmpty())
        return nullptr;
    if (filled)
        Volume__destructor(storage);
    VolumeManager__getById(storage, id, QString());
    filled = true;
    return Volume__isValid(storage) ? storage : nullptr;
}
