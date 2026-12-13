#pragma once

#include <QList>
#include <QObject>
#include <QString>

// Nickel uses 0 to 18
enum LibrarySubFilter { FILTER_UNREAD = 4, FILTER_UNFINISHED = 19 };

// Nickel's filter functions, filled in by NickelHook
extern QList<LibrarySubFilter> (*SubFilters__bookFilters)();
extern QObject *(*SubFilters__createFilter)(LibrarySubFilter filter);
extern QString (*SubFilters__serialized)(LibrarySubFilter filter);
extern LibrarySubFilter (*SubFilters__deserialized)(const QString &text);
extern QString (*SubFilters__shortDisplayString)(LibrarySubFilter filter);
extern int (*SubFilters__menuGroup)(LibrarySubFilter filter);
extern const char *(*SubFilters__event)(LibrarySubFilter filter);
extern void *ReadingStatusFilter__vtable;
extern void *ReadingStatusFilter__filter;
