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


# Filter program...
cupsfiltersdir	=	$(CUPS_SERVERBIN)/filter
cupsfilters_PROGRAMS =	rastertorollo

rastertorollo_SOURCES =	rastertorollo.c rollo-dither.c rollo-dither.h
rastertorollo_LDADD =	$(CUPS_LIBS)


# PPD files...
ppdmodeldir	=	$(CUPS_DATADIR)/model
dist_ppdmodel_DATA =	rollo-x1038.ppd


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
		rollo-cups-driver.spec


# Extra clean targets...
clean-local:
	$(RM) clang.log cppcheck.log

# Install into the configured prefix when running "make distcheck"...
AM_DISTCHECK_CONFIGURE_FLAGS = \
	--with-cups-datadir='$${prefix}/share/cups' \
	--with-cups-serverbin='$${prefix}/libexec/cups'


# Scan code with the Clang static analyzer <https://clang-analyzer.llvm.org>
clang:
	echo "clang $(AM_CPPFLAGS) $(AM_CFLAGS) --analyze ..."
	clang $(AM_CPPFLAGS) $(AM_CFLAGS) --analyze $(rastertorollo_SOURCES:.h=) 2>clang.log
	rm -rf *.plist
	@test -s clang.log && (echo ""; echo "Errors detected:"; echo ""; cat clang.log; exit 1) || exit 0


# Scan code with Cppcheck <https://cppcheck.sourceforge.io>
cppcheck:
	echo "cppcheck $(AM_CPPFLAGS) --template=gcc --addon=cert.py --suppress=cert-MSC24-C --suppress=cert-EXP05-C --suppress=cert-API01-C ... 2>cppcheck.log"
	cppcheck $(AM_CPPFLAGS) --template=gcc --addon=cert.py --suppress=cert-MSC24-C --suppress=cert-EXP05-C --suppress=cert-API01-C $(rastertorollo_SOURCES:.h=) 2>cppcheck.log
	@test -s cppcheck.log && (echo ""; echo "Errors detected:"; echo ""; cat cppcheck.log; exit 1) || exit 0

.PHONY: clang cppcheck
