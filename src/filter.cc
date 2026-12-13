// "Unfinished" filter: books being read plus books not started
#include <cstring>

#include "filter.h"
#include "nickel.h"
#include "text.h"

static const int VTABLE_SLOTS = 60 / 4;  // _ZTV19ReadingStatusFilterI6VolumeE is 60 bytes
static const char *UNFINISHED_ID = "filterByUnfinished()";

QList<LibrarySubFilter> (*SubFilters__bookFilters)();
QObject *(*SubFilters__createFilter)(LibrarySubFilter filter);
QString (*SubFilters__serialized)(LibrarySubFilter filter);
LibrarySubFilter (*SubFilters__deserialized)(const QString &text);
QString (*SubFilters__shortDisplayString)(LibrarySubFilter filter);
int (*SubFilters__menuGroup)(LibrarySubFilter filter);
const char *(*SubFilters__event)(LibrarySubFilter filter);
void *ReadingStatusFilter__vtable;
void *ReadingStatusFilter__filter;

static bool isUnfinished(void *, const Volume *volume) {
    return !Content__isFinished(volume);
}

// A native filter's vtable with only the comparison replaced: Nickel uses and deletes it like its own
static void **unfinishedTable() {
    static void *table[VTABLE_SLOTS];
    static bool ready = false;
    if (!ready && ReadingStatusFilter__vtable && ReadingStatusFilter__filter) {
        memcpy(table, ReadingStatusFilter__vtable, sizeof table);
        for (void *&slot : table)
            if (slot == ReadingStatusFilter__filter) {
                slot  = reinterpret_cast<void *>(&isUnfinished);
                ready = true;
            }
    }
    return ready ? table + 2 : nullptr;
}

extern "C" __attribute__((visibility("default")))
QList<LibrarySubFilter> _ng_book_filters() {
    QList<LibrarySubFilter> filters = SubFilters__bookFilters();
    bool complete = SubFilters__createFilter && SubFilters__serialized && SubFilters__deserialized
                 && SubFilters__shortDisplayString && SubFilters__menuGroup && SubFilters__event && unfinishedTable();
    int unread = filters.indexOf(FILTER_UNREAD);
    if (complete && unread >= 0)
        filters.insert(unread, FILTER_UNFINISHED);
    return filters;
}

extern "C" __attribute__((visibility("default")))
QObject *_ng_create_filter(LibrarySubFilter filter) {
    if (filter != FILTER_UNFINISHED)
        return SubFilters__createFilter(filter);
    void **table = unfinishedTable();
    if (!table)
        return nullptr;  // no filter, like "All"
    QObject *unfinished = SubFilters__createFilter(FILTER_UNREAD);
    *reinterpret_cast<void ***>(unfinished) = table;
    return unfinished;
}

extern "C" __attribute__((visibility("default")))
QString _ng_filter_serialized(LibrarySubFilter filter) {
    return filter == FILTER_UNFINISHED ? QString(UNFINISHED_ID) : SubFilters__serialized(filter);
}

extern "C" __attribute__((visibility("default")))
LibrarySubFilter _ng_filter_deserialized(const QString &text) {
    return text.contains(UNFINISHED_ID) ? FILTER_UNFINISHED : SubFilters__deserialized(text);
}

extern "C" __attribute__((visibility("default")))
QString _ng_filter_name(LibrarySubFilter filter) {
    return filter == FILTER_UNFINISHED ? Text::unfinished() : SubFilters__shortDisplayString(filter);
}

// Next to the other reading states
extern "C" __attribute__((visibility("default")))
int _ng_filter_group(LibrarySubFilter filter) {
    return SubFilters__menuGroup(filter == FILTER_UNFINISHED ? FILTER_UNREAD : filter);
}

extern "C" __attribute__((visibility("default")))
const char *_ng_filter_event(LibrarySubFilter filter) {
    return SubFilters__event(filter == FILTER_UNFINISHED ? FILTER_UNREAD : filter);
}
