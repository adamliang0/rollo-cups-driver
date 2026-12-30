dnl SPDX-License-Identifier: GPL-3.0-only
dnl
dnl Configuration script for the Rollo CUPS Printer Driver.
dnl
dnl Copyright © 2024 by Nelu LLC.
dnl
dnl This program is free software.  Distribution and use rights are outlined in
dnl the file "COPYING".
dnl

AC_PREREQ([2.71])

AC_INIT([rollo-cups-driver],
        [2.0.0],
        [https://support.rollo.com/support/home],
        [rollo-cups-driver],
        [https://support.rollo.com/support/home])
AC_CONFIG_SRCDIR([rastertorollo.c])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_HEADERS([config.h])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wall -Werror])

AC_DEFINE_UNQUOTED([ROLLO_VERSION], ["$PACKAGE_VERSION"], [Version number])

dnl Get the build and host platforms...
AC_CANONICAL_HOST

AC_USE_SYSTEM_EXTENSIONS

dnl Standard programs...
AC_PROG_CC
AC_PROG_INSTALL

dnl Compiler flags that are added to the build...
ROLLO_CFLAGS=""
ROLLO_LDFLAGS=""

dnl Check whether the compiler accepts a given option...
AC_DEFUN([ROLLO_CHECK_CFLAG], [
  AC_MSG_CHECKING([whether the compiler supports $1])
  rollo_save_CFLAGS="$CFLAGS"
  CFLAGS="$CFLAGS $1 -Werror"
  AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[]], [[]])], [
    AC_MSG_RESULT([yes])
    ROLLO_CFLAGS="$ROLLO_CFLAGS $1"
  ], [
    AC_MSG_RESULT([no])
  ])
  CFLAGS="$rollo_save_CFLAGS"
])

dnl Check whether the linker accepts a given option...
AC_DEFUN([ROLLO_CHECK_LDFLAG], [
  AC_MSG_CHECKING([whether the linker supports $1])
  rollo_save_LDFLAGS="$LDFLAGS"
  LDFLAGS="$LDFLAGS $1"
  AC_LINK_IFELSE([AC_LANG_PROGRAM([[]], [[]])], [
    AC_MSG_RESULT([yes])
    ROLLO_LDFLAGS="$ROLLO_LDFLAGS $1"
  ], [
    AC_MSG_RESULT([no])
  ])
  LDFLAGS="$rollo_save_LDFLAGS"
])

dnl AC_PROG_CC selects the newest C standard supported by the compiler


dnl Installation directories...
AC_ARG_WITH([cups-datadir], AS_HELP_STRING([--with-cups-datadir=DIR], [CUPS data directory, default: auto-detect]), [], [with_cups_datadir=no])
AC_ARG_WITH([cups-serverbin], AS_HELP_STRING([--with-cups-serverbin=DIR], [CUPS server binary directory, default: auto-detect]), [], [with_cups_serverbin=no])

dnl CUPS and PAPPL libraries...
AC_ARG_ENABLE([pappl],
  AS_HELP_STRING([--enable-pappl], [build the PAPPL printer application, default: auto]),
  [], [enable_pappl=auto])

AC_PATH_TOOL([PKG_CONFIG], [pkg-config])
AC_PATH_TOOL([CUPS_CONFIG], [cups-config])
build_pappl="no"
cups_found="no"

AC_MSG_CHECKING([for CUPS v3 and PAPPL v2])
AS_IF([test "x$enable_pappl" != "xno" && test -n "$PKG_CONFIG" && "$PKG_CONFIG" --exists cups3 && "$PKG_CONFIG" --exists pappl2], [
  CUPS_VERSION="$("$PKG_CONFIG" --modversion cups3)"
  CUPS_CFLAGS="$("$PKG_CONFIG" --cflags cups3)"
  CUPS_LIBS="$("$PKG_CONFIG" --libs cups3)"
  PAPPL_VERSION="$("$PKG_CONFIG" --modversion pappl2)"
  PAPPL_CFLAGS="$("$PKG_CONFIG" --cflags pappl2)"
  PAPPL_LIBS="$("$PKG_CONFIG" --libs pappl2)"
  pappl_ver_major="${PAPPL_VERSION%%.*}"
  AS_IF([test "$pappl_ver_major" -lt 2], [
    AC_MSG_RESULT([no])
    AC_MSG_ERROR([PAPPL 2 or later is required for the Rollo printer application.])
  ])
  build_pappl="yes"
  cups_found="yes"
  AC_MSG_RESULT([yes, CUPS v$CUPS_VERSION, PAPPL v$PAPPL_VERSION])
], [
  AC_MSG_RESULT([no])
  AS_IF([test "x$enable_pappl" = "xyes"], [
    AC_MSG_ERROR([PAPPL 2 and CUPS 3 are required for --enable-pappl.])
  ])
])

AS_IF([test "x$build_pappl" = "xyes"], [
  rollo_save_CPPFLAGS="$CPPFLAGS"
  CPPFLAGS="$CPPFLAGS $CUPS_CFLAGS $PAPPL_CFLAGS"
  AC_CHECK_HEADERS([cups/cups.h cups/raster.h cups/pwg.h pappl/pappl.h], [], [
    AC_MSG_ERROR([CUPS 3 and PAPPL 2 development headers are required for the Rollo printer application.])
  ])
  CPPFLAGS="$rollo_save_CPPFLAGS"
  CUPS_DATADIR=""
  CUPS_SERVERBIN=""
], [
  AC_MSG_CHECKING([for CUPS library v2.2 or higher])
  AS_IF([test -n "$PKG_CONFIG" && "$PKG_CONFIG" --exists cups], [
    CUPS_VERSION="$("$PKG_CONFIG" --modversion cups)"
    CUPS_CFLAGS="$("$PKG_CONFIG" --cflags cups)"
    CUPS_LIBS="$("$PKG_CONFIG" --libs cups)"
    AS_IF([test -n "$PKG_CONFIG" && "$PKG_CONFIG" --exists cupsimage], [
      CUPS_LIBS="$("$PKG_CONFIG" --libs cupsimage) $CUPS_LIBS"
    ])
    CUPS_DATADIR="$("$PKG_CONFIG" --variable=cups_datadir cups)"
    CUPS_SERVERBIN="$("$PKG_CONFIG" --variable=cups_serverbin cups)"
    cups_found="yes"
  ], [test -n "$CUPS_CONFIG"], [
    CUPS_VERSION="$("$CUPS_CONFIG" --version)"
    CUPS_CFLAGS="$("$CUPS_CONFIG" --cflags)"
    CUPS_LIBS="$("$CUPS_CONFIG" --image --libs)"
    CUPS_DATADIR="$("$CUPS_CONFIG" --datadir)"
    CUPS_SERVERBIN="$("$CUPS_CONFIG" --serverbin)"
    cups_found="yes"
  ])

  AS_IF([test "x$cups_found" = "xyes"], [
    cups_ver_major="${CUPS_VERSION%%.*}"
    cups_ver_rest="${CUPS_VERSION#*.}"
    cups_ver_minor="${cups_ver_rest%%.*}"

    AS_IF([test "$cups_ver_major" -lt 2 || { test "$cups_ver_major" -eq 2 && test "$cups_ver_minor" -lt 2; }], [
      AC_MSG_RESULT([no, v$CUPS_VERSION found])
      AC_MSG_ERROR([CUPS 2.2 or later is required for the Rollo CUPS printer driver.])
    ])

    AC_MSG_RESULT([yes, v$CUPS_VERSION])

    AS_IF([test "x$with_cups_datadir" != "xno"], [
      CUPS_DATADIR="$with_cups_datadir"
    ])
    AS_IF([test "x$with_cups_serverbin" != "xno"], [
      CUPS_SERVERBIN="$with_cups_serverbin"
    ])

    AS_IF([test -z "$CUPS_DATADIR" || test -z "$CUPS_SERVERBIN"], [
      AC_MSG_ERROR([Unable to determine the CUPS data and server binary directories.])
    ])

    rollo_save_CPPFLAGS="$CPPFLAGS"
    CPPFLAGS="$CPPFLAGS $CUPS_CFLAGS"
    AC_CHECK_HEADERS([cups/cups.h cups/ppd.h cups/raster.h], [], [
      AC_MSG_ERROR([CUPS development headers are required for the Rollo CUPS printer driver.])
    ])
    CPPFLAGS="$rollo_save_CPPFLAGS"
  ], [
    AC_MSG_RESULT([no])
    AC_MSG_ERROR([CUPS 2.2 or later is required for the Rollo CUPS printer driver.])
  ])
])

AC_SUBST([CUPS_CFLAGS])
AC_SUBST([CUPS_LIBS])
AC_SUBST([CUPS_DATADIR])
AC_SUBST([CUPS_SERVERBIN])
AC_SUBST([PAPPL_CFLAGS])
AC_SUBST([PAPPL_LIBS])
AM_CONDITIONAL([BUILD_PAPPL], [test "x$build_pappl" = "xyes"])


dnl Extra compiler options...
AC_ARG_ENABLE([debug], AS_HELP_STRING([--enable-debug], [turn on debugging, default=no]))
AC_ARG_ENABLE([maintainer], AS_HELP_STRING([--enable-maintainer], [turn on maintainer mode, default=no]))
AC_ARG_WITH([sanitizer], AS_HELP_STRING([--with-sanitizer], [build with address, leak, memory, or undefined sanitizer, default=no]), [], [with_sanitizer=no])

AS_IF([test "x$with_sanitizer" = "xyes"], [
  with_sanitizer="address"
], [test "x$with_sanitizer" != "xaddress" && test "x$with_sanitizer" != "xleak" && test "x$with_sanitizer" != "xmemory" && test "x$with_sanitizer" != "xundefined" && test "x$with_sanitizer" != "xno"], [
  AC_MSG_ERROR([Unsupported --with-sanitizer value "$with_sanitizer" specified.])
])

AS_IF([test "x$enable_debug" = "xyes"], [
  AC_DEFINE([DEBUG], [1], [Define to 1 to enable debugging.])
  AC_DEFINE([DEBUG_GUARDS], [1], [Define to 1 to enable debugging guards.])
  ROLLO_CFLAGS="$ROLLO_CFLAGS -g"
])

dnl Warning flags...
for warning in -Wall -Wextra -Wpedantic -Wshadow -Wpointer-arith -Wstrict-prototypes -Wmissing-prototypes -Wwrite-strings -Wredundant-decls; do
  ROLLO_CHECK_CFLAG([$warning])
done

dnl Maintainer mode enables -Werror...
AS_IF([test "x$enable_maintainer" = "xyes"], [
  ROLLO_CFLAGS="$ROLLO_CFLAGS -Werror"
])

dnl The address sanitizer is not compatible with _FORTIFY_SOURCE...
AS_IF([test "x$with_sanitizer" != "xno"], [
  # Use -fsanitize=FOO with debugging...
  ROLLO_CFLAGS="$ROLLO_CFLAGS -fsanitize=$with_sanitizer -fno-omit-frame-pointer"
  ROLLO_LDFLAGS="$ROLLO_LDFLAGS -fsanitize=$with_sanitizer"
], [
  AC_MSG_CHECKING([whether _FORTIFY_SOURCE is already defined])
  AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#ifdef _FORTIFY_SOURCE
#error _FORTIFY_SOURCE is defined
#endif
]], [[]])], [
    AC_MSG_RESULT([no])
    rollo_fortify=""
    for rollo_level in 3 2; do
      AC_MSG_CHECKING([whether the compiler supports _FORTIFY_SOURCE=$rollo_level])
      rollo_save_CFLAGS="$CFLAGS"
      CFLAGS="$CFLAGS -Werror -D_FORTIFY_SOURCE=$rollo_level"
      AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[]], [[]])], [
        AC_MSG_RESULT([yes])
        rollo_fortify="$rollo_level"
      ], [
        AC_MSG_RESULT([no])
      ])
      CFLAGS="$rollo_save_CFLAGS"
      test -n "$rollo_fortify" && break
    done
    AS_IF([test -n "$rollo_fortify"], [
      ROLLO_CFLAGS="$ROLLO_CFLAGS -D_FORTIFY_SOURCE=$rollo_fortify"
    ])
  ], [
    AC_MSG_RESULT([yes])
  ])
])

dnl See if PIE options are supported...
AS_CASE(["$host_os"], [darwin*], [
  # macOS builds position-independent executables by default...
], [*], [
  ROLLO_CHECK_CFLAG([-fPIE])
  ROLLO_CHECK_LDFLAG([-pie])
])

dnl OS-specific compiler options...
AS_CASE(["$host_os"], [linux*], [
  AC_MSG_CHECKING([for OS-specific compiler options])
  # Mark read-only sections as relocatable to random addresses...
  ROLLO_CHECK_LDFLAG([-Wl,-z,relro,-z,now])
  AC_MSG_RESULT([-Wl,-z,relro,-z,now])
], [darwin*], [
  # Target macOS 11 (the first release to support Apple Silicon) and build
  # "universal" binaries when the compiler supports the required architectures
  # and the user has not specified their own -arch or -mmacosx-version-min
  # option...
  AC_MSG_CHECKING([for OS-specific compiler options])
  AS_IF([echo " $CPPFLAGS $CFLAGS $LDFLAGS $ROLLO_CFLAGS $ROLLO_LDFLAGS" | grep -q -e '-arch' -e '-mmacosx-version-min'], [
    AC_MSG_RESULT([none])
  ], [
    rollo_save_CFLAGS="$CFLAGS"
    rollo_save_LDFLAGS="$LDFLAGS"
    CFLAGS="$CFLAGS -mmacosx-version-min=11.0 -arch x86_64 -arch arm64"
    LDFLAGS="$LDFLAGS -mmacosx-version-min=11.0 -arch x86_64 -arch arm64"

    AC_LINK_IFELSE([AC_LANG_PROGRAM([[]], [[]])], [
      ROLLO_CFLAGS="$ROLLO_CFLAGS -mmacosx-version-min=11.0 -arch x86_64 -arch arm64"
      ROLLO_LDFLAGS="$ROLLO_LDFLAGS -mmacosx-version-min=11.0 -arch x86_64 -arch arm64"
      AC_MSG_RESULT([-mmacosx-version-min=11.0 -arch x86_64 -arch arm64])
    ], [
      CFLAGS="$rollo_save_CFLAGS"
      LDFLAGS="$rollo_save_LDFLAGS"
      ROLLO_CHECK_CFLAG([-mmacosx-version-min=11.0])
      ROLLO_CHECK_LDFLAG([-mmacosx-version-min=11.0])
      AC_MSG_RESULT([-mmacosx-version-min=11.0])
    ])

    CFLAGS="$rollo_save_CFLAGS"
    LDFLAGS="$rollo_save_LDFLAGS"
  ])
], [*], [
  AC_MSG_CHECKING([for OS-specific compiler options])
  AC_MSG_RESULT([none])
])


dnl Extra linker options...
AC_ARG_WITH([ldflags], AS_HELP_STRING([--with-ldflags=...], [Specify additional LDFLAGS]), [
  LDFLAGS="$withval $LDFLAGS"
])

AC_SUBST([ROLLO_CFLAGS])
AC_SUBST([ROLLO_LDFLAGS])


dnl Generate the Makefile...
AC_CONFIG_FILES([Makefile
                 rollo-x1038.ppd])
AC_OUTPUT
