# SPDX-License-Identifier: GPL-3.0-only
#
# RPM "spec" file for the Rollo CUPS Driver.
#
# Copyright © 2024 by Nelu LLC.
#
# This program is free software.  Distribution and use rights are outlined in
# the file "COPYING".
#

Summary: Rollo CUPS Driver
Name: rollo-cups-driver
Version: 2.0.0
Release: 1%{?dist}
License: GPL-3.0-only
URL: https://github.com/nelullc/rollo-cups-driver
Source0: https://github.com/nelullc/rollo-cups-driver/releases/download/v%{version}/%{name}-%{version}.tar.gz
Packager: Rollo Support <support@rollo.com>
Vendor: Nelu LLC

# Package names are as defined for Red Hat (and clone) distributions
BuildRequires: cups-devel
BuildRequires: gcc
BuildRequires: make

%description
A CUPS printer driver for the Rollo X1038 label printer.

%prep
%autosetup

%build
%configure
%make_build

%install
%make_install

%files
%license COPYING
%{_prefix}/lib/cups/filter/rastertorollo
%{_datadir}/cups/model/rollo-x1038.ppd

%changelog
* Tue Dec 29 2026 Rollo Support <support@rollo.com> - 2.0.0-1
- New upstream release.
- Added a PAPPL 2 printer application for CUPS 3 with legacy CUPS 2
  filter fallback.

* Tue Dec 29 2026 Rollo Support <support@rollo.com> - 1.9.0-1
- New upstream release.
- Modernized the build system, hardened raster handling, and fixed
  dithering, image-box, and output error edge cases.

* Tue Dec 29 2026 Rollo Support <support@rollo.com> - 1.8.4-1
- New upstream release.
- Modernized the build system and packaging.

* Mon Jun 17 2024 Michael Sweet <msweet@lakesiderobotics.ca>

- Fixed dither buffering that caused black labels (Issue #1)

* Fri Apr 19 2024 Michael Sweet <msweet@lakesiderobotics.ca>

- Updated to 1.8.3.
