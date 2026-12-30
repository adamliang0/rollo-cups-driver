#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
#
# Verify that release metadata agrees with configure.ac.

set -eu

srcdir=${1:-.}

# AC_INIT arguments are on separate lines: read the line after AC_INIT.
version=$(awk '/^AC_INIT\(/ { getline; gsub(/[][ \t,]/, ""); print; exit }' "$srcdir/configure.ac")
if [ -z "$version" ]; then
  echo "check-version: unable to read version from configure.ac" >&2
  exit 1
fi

if ! grep -q '\*FileVersion: "@PACKAGE_VERSION@"' "$srcdir/rollo-x1038.ppd.in"; then
  echo "check-version: PPD template does not use @PACKAGE_VERSION@" >&2
  exit 1
fi

if ! grep -qx "Version: $version" "$srcdir/rollo-cups-driver.spec"; then
  echo "check-version: rollo-cups-driver.spec Version is not $version" >&2
  exit 1
fi

if ! grep -q "^rollo-cups-driver ($version" "$srcdir/debian/changelog"; then
  echo "check-version: debian/changelog does not start with $version" >&2
  exit 1
fi

if ! grep -q "^v$version$" "$srcdir/CHANGES.md"; then
  echo "check-version: CHANGES.md has no v$version section" >&2
  exit 1
fi

echo "Version metadata matches $version."
