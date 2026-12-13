#include <NickelHook.h>

#include "cell.h"
#include "filter.h"
#include "mode.h"
#include "nickel.h"
#include "recent.h"
#include "series.h"

QString (*BookWidget__getReadStatus)(QWidget *_this, const Volume *volume);
void (*GridController__constructor)(void *_this, int rows, int columns, void *source);
void *(*MainWindow__controllerWithObjectName)(void *_this, const QString &name);
bool (*Content__isFinished)(const Volume *volume);
int (*Content__getReadStatus)(const Volume *volume);
QString (*Content__getId)(const Volume *volume);
QRect (*PixmapView__calculateTargetRect)(const QWidget *_this);
void (*SeriesGridWidget__setContent)(QWidget *_this, const Series *series);
void (*SeriesList__constructor)(void *_this, void *source, int rows, int columns);
void (*SeriesListWidget__setContent)(QWidget *_this, const Series *series);
const Volume *(*Series__mostRecentBook)(const Series *series);
int (*Series__ebookCount)(const Series *series);
QByteArray (*Series__id)(const Series *series);
void (*VolumeManager__getById)(Volume *result, const QString &id, const QString &database);
void (*Volume__destructor)(Volume *volume);
bool (*Volume__isValid)(const Volume *volume);
QRect (*VolumePackCoverView__calculateTargetRect)(const QWidget *_this);

static const char *MENU_PATH = "/mnt/onboard/.adds/nm/nickelgrid";

// View used to build the last grid
static Mode builtMode;
// Nickel also uses the most recent book to suggest the next one: only replace it while drawing
static bool drawingSeries = false;

static int grid_init() {
    ModeFile::recover();
    builtMode = ModeFile::read();
    return 0;
}

static bool grid_uninstall() {
    ModeFile::remove();
    nh_delete_file(MENU_PATH);
    for (const char *file : {"/icons/large.png", "/icons/compact.png", "/icons/original.png", "/icons/lucide.txt",
                             "/LICENSE", "/LICENSE-NickelHook"})
        nh_delete_file(qPrintable(QString(NICKELGRID_DIR) + file));
    nh_delete_dir(NICKELGRID_DIR "/icons");
    nh_delete_dir(NICKELGRID_DIR);
    return true;
}

static struct nh_info GridInfo = (struct nh_info){
    .name            = "NickelGrid",
    .desc            = "Library grid with larger covers and no text",
    .uninstall_flag  = "/mnt/onboard/nickelgrid_uninstall",
    .uninstall_xflag = NICKELGRID_DIR,
    .failsafe_delay  = 10,
};

// clang-format off
static struct nh_hook GridHooks[] = {
    // Called every time a cell gets a book
    { .sym = "_ZN10BookWidget13getReadStatusERK6Volume",
      .sym_new = "_ng_get_read_status",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(BookWidget__getReadStatus),
      .desc = "Large cover and progress" },
    { .sym = "_ZN31NickelGridLibraryControllerBaseC2Eii14QSharedPointerI17LibraryDataSourceI6VolumeEE",
      .sym_new = "_ng_grid_constructor",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(GridController__constructor),
      .desc = "Rows and columns",
      .optional = true },
    // The Series tab has its own grid
    { .sym = "_ZN16SeriesGridWidget10setContentERK6Series",
      .sym_new = "_ng_series_set_content",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SeriesGridWidget__setContent),
      .desc = "Series: large cover and book count",
      .optional = true },
    { .sym = "_ZN16SeriesListWidget10setContentERK6Series",
      .sym_new = "_ng_series_list_set_content",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SeriesListWidget__setContent),
      .desc = "Series list: first book's cover",
      .optional = true },
    { .sym = "_ZNK6Series14mostRecentBookEv",
      .sym_new = "_ng_series_cover_book",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(Series__mostRecentBook),
      .desc = "Series: first book's cover",
      .optional = true },
    { .sym = "_ZN24SeriesListControllerBaseC2E14QSharedPointerI17LibraryDataSourceI6SeriesEEii",
      .sym_new = "_ng_series_constructor",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SeriesList__constructor),
      .desc = "Series: rows and columns",
      .optional = true },
    // Only used by LibraryNavMixin::showLibrary(), to reuse the library if already open
    { .sym = "_ZN20MainWindowController24controllerWithObjectNameERK7QString",
      .sym_new = "_ng_controller_with_object_name",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(MainWindow__controllerWithObjectName),
      .desc = "Rebuild the library when the view changes",
      .optional = true },
    // "Unfinished" filter (filter.cc)
    { .sym = "_ZN17LibrarySubFilters11bookFiltersEv",
      .sym_new = "_ng_book_filters",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__bookFilters),
      .desc = "Unfinished: bookFilters",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters12createFilterE16LibrarySubFilter",
      .sym_new = "_ng_create_filter",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__createFilter),
      .desc = "Unfinished: createFilter",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters10serializedE16LibrarySubFilter",
      .sym_new = "_ng_filter_serialized",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__serialized),
      .desc = "Unfinished: serialized",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters12deserializedERK7QString",
      .sym_new = "_ng_filter_deserialized",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__deserialized),
      .desc = "Unfinished: deserialized",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters18shortDisplayStringE16LibrarySubFilter",
      .sym_new = "_ng_filter_name",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__shortDisplayString),
      .desc = "Unfinished: shortDisplayString",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters9menuGroupE16LibrarySubFilter",
      .sym_new = "_ng_filter_group",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__menuGroup),
      .desc = "Unfinished: menuGroup",
      .optional = true },
    { .sym = "_ZN17LibrarySubFilters5eventE16LibrarySubFilter",
      .sym_new = "_ng_filter_event",
      .lib = "libnickel.so.1.0.0",
      .out = nh_symoutptr(SubFilters__event),
      .desc = "Unfinished: event",
      .optional = true },
    {0},
};

static struct nh_dlsym GridSymbols[] = {
    { .name = "_ZNK7Content10isFinishedEv",             .out = nh_symoutptr(Content__isFinished) },
    { .name = "_ZNK10PixmapView19calculateTargetRectEv", .out = nh_symoutptr(PixmapView__calculateTargetRect) },
    { .name = "_ZNK7Content13getReadStatusEv",          .out = nh_symoutptr(Content__getReadStatus) },
    { .name = "_ZNK7Content5getIdEv",                   .out = nh_symoutptr(Content__getId) },
    { .name = "_ZNK6Series2idEv",                       .out = nh_symoutptr(Series__id) },
    { .name = "_ZN13VolumeManager7getByIdERK7QStringS2_", .out = nh_symoutptr(VolumeManager__getById) },
    { .name = "_ZN6VolumeD1Ev",                         .out = nh_symoutptr(Volume__destructor) },
    { .name = "_ZNK6Volume7isValidEv",                  .out = nh_symoutptr(Volume__isValid) },
    { .name = "_ZNK6Series10ebookCountEv",              .out = nh_symoutptr(Series__ebookCount) },
    { .name = "_ZNK19VolumePackCoverView19calculateTargetRectEv", .out = nh_symoutptr(VolumePackCoverView__calculateTargetRect) },
    { .name = "_ZTV19ReadingStatusFilterI6VolumeE",     .out = nh_symoutptr(ReadingStatusFilter__vtable),
      .desc = "Unfinished: vtable", .optional = true },
    { .name = "_ZN19ReadingStatusFilterI6VolumeE6filterERKS0_", .out = nh_symoutptr(ReadingStatusFilter__filter),
      .desc = "Unfinished: comparison", .optional = true },
    {0},
};
// clang-format on

NickelHook(.init = grid_init, .info = &GridInfo, .hook = GridHooks, .dlsym = GridSymbols, .uninstall = grid_uninstall);

extern "C" __attribute__((visibility("default")))
QString _ng_get_read_status(QWidget *_this, const Volume *volume) {
    QString status = BookWidget__getReadStatus(_this, volume);
    bool isNew = Content__getReadStatus(volume) == 0 && recentlyDownloaded(Content__getId(volume));
    Cell::updateBook(_this, status, Content__isFinished(volume), isNew);
    return status;
}

extern "C" __attribute__((visibility("default")))
const Volume *_ng_series_cover_book(const Series *series) {
    const Volume *first = drawingSeries ? SeriesCovers::firstBook(series) : nullptr;
    return first ? first : Series__mostRecentBook(series);
}

extern "C" __attribute__((visibility("default")))
void _ng_series_list_set_content(QWidget *_this, const Series *series) {
    drawingSeries = true;
    SeriesListWidget__setContent(_this, series);
    drawingSeries = false;
}

extern "C" __attribute__((visibility("default")))
void _ng_series_set_content(QWidget *_this, const Series *series) {
    drawingSeries = true;
    SeriesGridWidget__setContent(_this, series);
    drawingSeries = false;
    Cell::updateSeries(_this, Series__ebookCount(series));
}

// Nickel uses 2 rows and 4 columns. Lists share these constructors with a single column.
static void chooseGrid(int &rows, int &columns) {
    if (rows != 2 || columns != 4)
        return;
    builtMode = ModeFile::read();
    if (builtMode == Mode::Large)
        columns = 3;
    else if (builtMode == Mode::Compact)
        rows = 3;
}

extern "C" __attribute__((visibility("default")))
void _ng_series_constructor(void *_this, void *source, int rows, int columns) {
    SeriesCovers::refresh();
    chooseGrid(rows, columns);
    SeriesList__constructor(_this, source, rows, columns);
}

extern "C" __attribute__((visibility("default")))
void _ng_grid_constructor(void *_this, int rows, int columns, void *source) {
    chooseGrid(rows, columns);
    GridController__constructor(_this, rows, columns, source);
}

// If the view changed, pretend no library is open: Nickel closes the old one and builds another
extern "C" __attribute__((visibility("default")))
void *_ng_controller_with_object_name(void *_this, const QString &name) {
    void *controller = MainWindow__controllerWithObjectName(_this, name);
    Mode mode = ModeFile::read();
    if (!controller || mode == builtMode)
        return controller;
    nh_log("view changed: rebuilding the library");
    builtMode = mode;
    return nullptr;
}
