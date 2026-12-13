# NickelGrid

Bigger covers in the Kobo library, with reading progress drawn on top of them.

![Original view, 6 large covers and 12 covers](docs/views.png)

*Screenshots from a Kobo Clara BW, with made-up covers. Left to right: Kobo's original view, 6 large covers, 12 covers.*

> [!WARNING]
> **Beta.** It has only been used on a Kobo Clara BW with firmware 4.46.23852. If you try it on another model, please open an issue and say how it went, ideally with a screenshot.

## What it does

- **6 large covers** per page (3×2) or **12 covers** (4×3), instead of Kobo's 8 (4×2).
- Removes the text under the covers. Progress, a check mark for finished books and a "New" badge (unread books that arrived in the last 30 days) go on the cover itself.
- Does the same in the **Series** tab: shows the cover of the first book in the series and how many books you have.
- Adds an **Unfinished** filter: everything you are reading plus everything you haven't started.

It doesn't change your books or write to Kobo's database. Lists and the home screen stay as they are.

## Compatibility

| Firmware | Status |
| --- | --- |
| 4.46.23852 | Used on a Clara BW |
| 4.30.18838 to 4.44.23552 | Not tested on a device. Every Nickel function the mod uses is present in the 7 versions checked |
| 5.x and 6.x | Not supported (they use Qt 6) |

Sizes scale with the screen, but other models, landscape and color screens have not been tested.

The texts the mod adds to the library are in English or Spanish, following the Kobo's language. Other languages get English. To add one, see [`src/text.cc`](src/text.cc).

## Install

1. Optional, but **required to change views**: install [NickelMenu](https://pgaskin.net/NickelMenu/). Without it you get the 6 large covers.
2. Download `KoboRoot.tgz` from the [releases page](../../releases), connect the Kobo by USB and copy it to the hidden `.kobo` folder.
3. Eject it and wait for it to restart.

## Change the view

In My Books, open NickelMenu's menu in the filter bar and choose **6 large covers**, **12 covers** or **Original view**. No restart needed.

<img src="docs/menu.png" width="266" alt="Menu with the three views">

The menu is in `.adds/nm/nickelgrid`. You can translate or rename the labels there, but updating NickelGrid overwrites that file.

## If something goes wrong

- If Nickel crashes within 20 seconds of first showing the new grid, the next start goes back to the original view.
- If it crashes within 10 seconds of starting up, NickelHook disables the mod.

## Uninstall

Create an empty file called `nickelgrid_uninstall` in the root of the Kobo (next to the `.kobo` folder) and restart it. The menu entries and settings are removed too.

## Build

With [NickelTC](https://github.com/pgaskin/NickelTC):

```sh
docker run --rm -u $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" ghcr.io/pgaskin/nickeltc:1.0 sh -c 'make && make koboroot'
```

`tests/run.sh` runs the tests on a PC. It needs g++ and Qt 5.

## Credits and license

[MIT](LICENSE). Built on [NickelHook](https://github.com/pgaskin/NickelHook) by Patrick Gaskin, also MIT and included in `NickelHook/`. That copy of `nh.c` has one change: if another mod has already hooked the same function, both hooks run.

Menu icons from [Lucide](https://lucide.dev), [ISC](res/lucide-license.txt).

Not affiliated with Rakuten Kobo.
