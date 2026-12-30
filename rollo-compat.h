// SPDX-License-Identifier: GPL-3.0-only
//
// CUPS version compatibility definitions for the Rollo driver.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#ifndef ROLLO_COMPAT_H
#define ROLLO_COMPAT_H
#include <cups/cups.h>
#include <cups/raster.h>

#if CUPS_VERSION_MAJOR >= 3
typedef cups_page_header_t rollo_page_header_t;
#else
typedef cups_page_header2_t rollo_page_header_t;
#endif // CUPS_VERSION_MAJOR >= 3

#endif // !ROLLO_COMPAT_H
