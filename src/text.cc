#include <QLocale>

#include "text.h"

// To add a language, add a case here. Nickel sets the default locale to the one chosen in its settings.
static QString pick(const char *english, const char *spanish) {
    switch (QLocale().language()) {
    case QLocale::Spanish: return QString::fromUtf8(spanish);
    default:               return QString::fromUtf8(english);
    }
}

QString Text::newBook() {
    return pick("New", "Nuevo");
}

QString Text::unfinished() {
    return pick("Unfinished", "Sin terminar");
}
