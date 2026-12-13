#pragma once

#include <QByteArray>
#include <QRect>
#include <QString>
#include <QWidget>

// Parts of Nickel used by the mod
typedef void Volume;
typedef void Series;
extern QByteArray (*Series__id)(const Series *series);
extern void (*VolumeManager__getById)(Volume *result, const QString &id, const QString &database);
extern void (*Volume__destructor)(Volume *volume);
extern bool (*Volume__isValid)(const Volume *volume);
extern QString (*BookWidget__getReadStatus)(QWidget *_this, const Volume *volume);
extern void (*GridController__constructor)(void *_this, int rows, int columns, void *source);
extern bool (*Content__isFinished)(const Volume *volume);
extern int (*Content__getReadStatus)(const Volume *volume);  // 0 unread, 1 reading, 2 finished
extern QString (*Content__getId)(const Volume *volume);
extern QRect (*PixmapView__calculateTargetRect)(const QWidget *_this);
extern QRect (*VolumePackCoverView__calculateTargetRect)(const QWidget *_this);
