# SPDX-License-Identifier: GPL-3.0-only
#
# Makefile.am for Rollo CUPS printer driver
#
# Copyright © 2020-2024 by Nelu LLC.
#
# This program is free software.  Distribution and use rights are outlined in
# the file "COPYING".
#

# Compiler and linker flags...
AM_CPPFLAGS	=	$(CUPS_CFLAGS)
AM_CFLAGS	=	$(ROLLO_CFLAGS)
AM_LDFLAGS	=	$(ROLLO_LDFLAGS)


COMMON_SOURCES = rollo-compat.h rollo-dither.c rollo-dither.h rollo-options.c rollo-options.h rollo-output.c rollo-output.h

if BUILD_PAPPL
# PAPPL printer application...
bin_PROGRAMS = rollo-pappl
rollo_pappl_SOURCES = rollo-pappl.c rollo-pappl.h $(COMMON_SOURCES)
rollo_pappl_CPPFLAGS = $(CUPS_CFLAGS) $(PAPPL_CFLAGS)
rollo_pappl_LDADD = $(PAPPL_LIBS) $(CUPS_LIBS)
SCAN_FILES = rollo-pappl.c $(COMMON_SOURCES)
else
# Filter program...
cupsfiltersdir	= 	$(CUPS_SERVERBIN)/filter
cupsfilters_PROGRAMS = rastertorollo

rastertorollo_SOURCES = rastertorollo.c $(COMMON_SOURCES)
rastertorollo_LDADD = $(CUPS_LIBS)
SCAN_FILES = rastertorollo.c $(COMMON_SOURCES)

# PPD files...
ppdmodeldir	= 	$(CUPS_DATADIR)/model
dist_ppdmodel_DATA = rollo-x1038.ppd
endif

# Extra files for distribution...
EXTRA_DIST	=	\
		CHANGES.md \
		README.md \
		bootstrap \
		debian/changelog \
		debian/control \
		debian/copyright \
		debian/rules \
		debian/source/format \
		makedebpkg \
		rollo-cups-driver.spec \
		rollo-x1038.ppd.in \
		tests/check-version.sh \
		tests/run-tests.sh


# Extra clean targets...
clean-local:
	$(RM) clang.log cppcheck.log

# Verify duplicated release metadata matches configure.ac...
check-local:
	$(SHELL) $(srcdir)/tests/check-version.sh $(srcdir)

# Install into the configured prefix when running "make distcheck"...
AM_DISTCHECK_CONFIGURE_FLAGS = \
	--with-cups-datadir='$${prefix}/share/cups' \
	--with-cups-serverbin='$${prefix}/libexec/cups'


# Scan code with the Clang static analyzer <https://clang-analyzer.llvm.org>
clang:
	echo "clang $(AM_CPPFLAGS) $(AM_CFLAGS) --analyze ..."
	clang $(AM_CPPFLAGS) $(AM_CFLAGS) --analyze $(SCAN_FILES:.h=) 2>clang.log
	rm -rf *.plist
	@test -s clang.log && (echo ""; echo "Errors detected:"; echo ""; cat clang.log; exit 1) || exit 0


# Scan code with Cppcheck <https://cppcheck.sourceforge.io>
cppcheck:
	echo "cppcheck $(AM_CPPFLAGS) --template=gcc --addon=cert.py --suppress=cert-MSC24-C --suppress=cert-EXP05-C --suppress=cert-API01-C ... 2>cppcheck.log"
	cppcheck $(AM_CPPFLAGS) --template=gcc --addon=cert.py --suppress=cert-MSC24-C --suppress=cert-EXP05-C --suppress=cert-API01-C $(SCAN_FILES:.h=) 2>cppcheck.log
	@test -s cppcheck.log && (echo ""; echo "Errors detected:"; echo ""; cat cppcheck.log; exit 1) || exit 0

.PHONY: clang cppcheck


# Regression tests...
if BUILD_PAPPL
TESTS = tests/check-pappl
check_PROGRAMS = tests/check-pappl
tests_check_pappl_SOURCES = tests/check-pappl.c rollo-pappl.c rollo-pappl.h $(COMMON_SOURCES)
tests_check_pappl_CPPFLAGS = $(CUPS_CFLAGS) $(PAPPL_CFLAGS) -DROLLO_PAPPL_NO_MAIN
tests_check_pappl_LDADD = $(PAPPL_LIBS) $(CUPS_LIBS)
else
TESTS = tests/run-tests.sh
check_PROGRAMS = tests/make-raster tests/check-output tests/check-options

tests_make_raster_SOURCES = tests/make-raster.c
tests_make_raster_LDADD = $(CUPS_LIBS)
tests_check_output_SOURCES = tests/check-output.c
tests_check_options_SOURCES = tests/check-options.c rollo-options.c rollo-options.h

AM_TESTS_ENVIRONMENT = \
	BUILD_DIR=$(abs_builddir); export BUILD_DIR; \
	SRC_DIR=$(abs_srcdir); export SRC_DIR; \
	PPD=$(abs_builddir)/rollo-x1038.ppd; export PPD;
endif
