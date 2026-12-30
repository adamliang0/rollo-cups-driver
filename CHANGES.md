Changes in Rollo CUPS Printer Driver
====================================
v2.0.0
------

- Added a PAPPL 2 printer application for CUPS 3 / PAPPL 2, supporting the
  Rollo X1038 with raw PWG raster and filtered raster jobs.
- Added standard IPP print-quality and media handling plus vendor options for
  darkness, print rate, media tracking, offsets, rotation, auto-dotted mode,
  and feed offset.
- Automatic build selection: PAPPL 2 is used when CUPS 3 and PAPPL 2 are
  available; the legacy CUPS 2 filter remains available otherwise.
- Centralized dither quality selection so both front ends share the same
  behavior, and added PAPPL option and metadata regression tests.


v1.9.0
------

- Switched to an Autoconf/Automake build system (Autoconf 2.71+, Automake
  1.16+), with a modern C standard (C11 or later), stricter compiler warnings, hardened build
  flags, and macOS 11+ universal (x86_64/arm64) builds.
- Fixed the `roAutoDotted` option lookup and the `roRotate` PPD order
  dependency.
- Hardened page and image-box handling, improved error handling, and fixed
  resource leaks in the raster filter.
- Updated Debian and RPM packaging and documentation for current toolchains.
- Fixed 1bpp and 8bpp K color-space input handling so white and black are
  not inverted.
- Propagated output write errors and truncated raster read errors so failed
  jobs return a non-zero status.
- Hardened PPD environment, line-size, and memory validation; debug output
  now requires `--enable-debug`.
- Added fallback support for older compilers without `_FORTIFY_SOURCE=3`.
- Added regression tests run by `make check`, a GitHub Actions CI workflow,
  SPDX identifiers, and version metadata checks.
- Fixed the distribution tarball name, included bootstrap and Debian source
  format files in `EXTRA_DIST`, added `cupsFilter2`, and ensured an unknown
  media tracking option falls back to the default 3 mm gap.
- Fixed dithering of the top and bottom image rows, completed the normal
  clustered-dot matrix range, and rejected unsupported color spaces and
  pages wider than the print head.
- Required complete raster line reads so truncated data fails cleanly.
- Fixed explicit zero right/bottom image-box edges, initialized output
  bitmaps to white for cancellation eject, and kept dark-page speed reduction
  active at low darkness settings. Stopped processing after output errors.


v1.8.4
------

- Fixed dither buffering that caused black labels (Issue #1)


v1.8.3
------

- Re-built driver for macOS 10.13 and higher.
- Packaged for Linux.


v1.8.2
------

- Added a post-install script to remove old Rollo PPDs.


v1.8.1
------

- Added 1.5" and 2" round labels, removed uncommon label sizes.
- Changed output code to center and offset output across the print head to fix
  output positioning.
- Fixed a label size bug.


v1.8.0
------

- New dithering algorithm and driver back-ported from AirPrint firmware.
