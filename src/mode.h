#pragma once

#ifndef NICKELGRID_DIR
#define NICKELGRID_DIR "/mnt/onboard/.adds/NickelGrid"
#endif

// How the library looks. Read from the file every time, so changing it needs no reboot.
enum class Mode { Original, Large, Compact };

namespace ModeFile {
    Mode read();
    // If Nickel crashed while first showing the grid, go back to the original view
    void recover();
    // Leave a marker during the first seconds of use after each boot
    void guardFirstUse();
    void remove();
}
