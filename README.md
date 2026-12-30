Rollo CUPS Printer Driver
=========================

This repository contains a printer application and legacy CUPS filter for the
[Rollo X1038][X1038] label printer.

When CUPS 3 and PAPPL 2 are available, the build produces the `rollo-pappl`
printer application.  Otherwise it builds the legacy CUPS filter and PPD for
CUPS 2.x.


Prerequisites
-------------

You need the following software to build this driver:

- A C11 compiler (GCC and Clang both work)
- The CUPS 2.2 (or later) libraries and headers, or CUPS 3 and PAPPL 2 for the
  printer application
- `make` and a POSIX-compatible shell

When building from a source checkout (rather than a release tarball), you
also need the autotools:

- Autoconf 2.71 or later
- Automake 1.16 or later

Fedora / RHEL / CentOS Stream:

    sudo dnf groupinstall 'Development Tools'
    sudo dnf install cups-devel

Debian / Raspberry Pi OS / Ubuntu:

    sudo apt-get install build-essential libcups2-dev libcupsimage2-dev

macOS:

CUPS development headers are provided by the Xcode Command Line Tools:

    xcode-select --install


Building the Driver
-------------------

Release tarballs include the generated `configure` script.  Source checkouts
need to regenerate it first:

    ./bootstrap         # only for source checkouts
    ./configure
    make

The configure script uses `pkg-config` or `cups-config` to learn the
appropriate compiler options and installation directories for the local
version of CUPS.  The following additional (developer) options are supported:

- `--enable-pappl`: Require the PAPPL printer application build (default: use
  it automatically when CUPS 3 and PAPPL 2 are found).
- `--disable-pappl`: Build the legacy CUPS 2.x filter and PPD even when CUPS 3
  and PAPPL 2 are available.
- `--enable-debug`: Build a debugging version of the driver.
- `--enable-maintainer`: Build in "maintainer" mode where warnings are errors.
- `--with-sanitizer=address`: Build with the AddressSanitizer enabled.
- `--with-sanitizer=leak`: Build with the LeakSanitizer enabled.
- `--with-sanitizer=memory`: Build with the MemorySanitizer enabled.
- `--with-sanitizer=undefined`: Build with the UndefinedSanitizer enabled.

When the PAPPL printer application is built, run `./rollo-pappl` to start the
server and use `./rollo-pappl add`, `./rollo-pappl submit`, and
`./rollo-pappl jobs` to manage the Rollo X1038.  The application supports
the same Rollo vendor options as the PPD (`roDarkness`, `roPrintRate`,
`roMediaTracking`, offsets, rotation, auto-dotted, and feed offset).

Once built you can install the driver with:

    sudo make install

To install into a staging directory (for packaging), use `DESTDIR`:

    make install DESTDIR=/path/to/staging

The `make check` target runs the regression tests and verifies that the
version in the packaging metadata matches `configure.ac`.  In the legacy build
the PPD file is generated from `rollo-x1038.ppd.in` by `configure`.

The `make distcheck` target performs a full build and install check of a
distribution tarball.

Supported CUPS versions
-----------------------

The legacy filter targets CUPS 2.2 and later 2.x releases and relies on
legacy PPD APIs (`ppdOpenFile()` and `cupsMarkOptions()`) to read printer
options.  With CUPS 3 and PAPPL 2 installed, the build instead produces the
`rollo-pappl` printer application, which uses IPP attributes and PAPPL raster
callbacks and does not depend on PPD files.

Debian packages can be built with `./makedebpkg`, and RPM packages can be
built from `rollo-cups-driver.spec`.


Releasing
---------

1. Update the version in `configure.ac` (`AC_INIT`).
2. Update the corresponding version in `rollo-cups-driver.spec`,
   `debian/changelog`, and `CHANGES.md`.
3. Run `./bootstrap && ./configure --enable-maintainer && make check` and
   fix any failures (including `check-version`).
4. Run `make distcheck` and verify the release tarball name matches the
   `Source0` URL in the RPM spec.


Legal Stuff
-----------

This code was produced under contract by [Lakeside Robotics Corporation][LRC]
and is Copyright © 2018-2024 by Nelu LLC.

This program is free software: you can redistribute it and/or modify it under
the terms of version 3 of the GNU General Public License as published by the
Free Software Foundation.

This program is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE.  See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program.  If not, see <https://www.gnu.org/licenses/>.


[LRC]: https://www.lakesiderobotics.ca
[X1038]: https://www.rollo.com/intro-print/
