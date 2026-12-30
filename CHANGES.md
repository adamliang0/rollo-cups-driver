Changes in Rollo CUPS Printer Driver
====================================

Unreleased
----------

- Switched to an Autoconf/Automake build system (Autoconf 2.71+, Automake
  1.16+), with a modern C standard (C11 or later), stricter compiler warnings, hardened build
  flags, and macOS 11+ universal (x86_64/arm64) builds.
- Fixed the `roAutoDotted` option lookup and the `roRotate` PPD order
  dependency.
- Hardened page and image-box handling, improved error handling, and fixed
  resource leaks in the raster filter.
- Updated Debian and RPM packaging and documentation for current toolchains.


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
