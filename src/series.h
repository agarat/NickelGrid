#pragma once

#include "nickel.h"

// First book of each series, to show its cover. Nickel only keeps track of the most recent one.
namespace SeriesCovers {
    // Read the database again on the next call
    void refresh();
    // Null if the first book is unknown. Valid until the next call.
    const Volume *firstBook(const Series *series);
}
