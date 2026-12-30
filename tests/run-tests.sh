#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
#
# Run regression tests for rastertorollo.

set -eu

BUILD_DIR=${BUILD_DIR:-.}
SRC_DIR=${SRC_DIR:-.}
PPD=${PPD:-$SRC_DIR/rollo-x1038.ppd}

MAKE_RASTER="$BUILD_DIR/tests/make-raster"
CHECK_OUTPUT="$BUILD_DIR/tests/check-output"
CHECK_OPTIONS="$BUILD_DIR/tests/check-options"
FILTER="$BUILD_DIR/rastertorollo"

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/rollo-test.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT INT TERM

fail()
{
  echo "FAIL: $*" >&2
  exit 1
}

run_filter()
{
  # run_filter NAME INPUT OPTIONS -> writes $tmpdir/NAME.out
  name=$1
  input=$2
  options=$3

  PPD="$PPD" "$FILTER" 1 user title 1 "$options" "$input" >"$tmpdir/$name.out" 2>"$tmpdir/$name.err" ||
    fail "$name: filter exited non-zero"
}

expect_line()
{
  grep -qx -- "$2" "$tmpdir/$1.out" || fail "$1: missing line '$2'"
}

check_bitmap()
{
  "$CHECK_OUTPUT" "$tmpdir/$1.out" "$2" "$3" "$4" ||
    fail "$1: bitmap check failed"
}

"$CHECK_OPTIONS" || fail "option parsing check failed"

# 1. 8bpp white and black in W and K color spaces.
for cs in W K; do
  for pat in white black; do
    name="8bpp-$cs-$pat"
    "$MAKE_RASTER" "$tmpdir/$name.ras" 64 16 8 "$cs" "$pat"
    run_filter "$name" "$tmpdir/$name.ras" ""
    expect_line "$name" "SIZE 8 mm ,2 mm"
    expect_line "$name" "REFERENCE 0,0"
    expect_line "$name" "GAP 3 mm,0 mm"
    expect_line "$name" "DENSITY 8"
    expect_line "$name" "SPEED 6"
    expect_line "$name" "SETC AUTODOTTED OFF"
    expect_line "$name" "CLS"
    if [ "$pat" = white ]; then
      check_bitmap "$name" 8 16 0xff
    else
      check_bitmap "$name" 8 16 0x00
    fi
  done
done

# 2. 1bpp white and black in W and K color spaces.
for cs in W K; do
  for pat in white black; do
    name="1bpp-$cs-$pat"
    "$MAKE_RASTER" "$tmpdir/$name.ras" 64 16 1 "$cs" "$pat"
    run_filter "$name" "$tmpdir/$name.ras" ""
    expect_line "$name" "SIZE 8 mm ,2 mm"
    if [ "$pat" = white ]; then
      check_bitmap "$name" 8 16 0xff
    else
      check_bitmap "$name" 8 16 0x00
    fi
  done
done

# 3. Image box cropping and offsets.
"$MAKE_RASTER" "$tmpdir/crop.ras" 64 32 8 W white 8 8 39 23
run_filter crop "$tmpdir/crop.ras" ""
expect_line crop "SIZE 4 mm ,2 mm"
check_bitmap crop 4 16 0xff

# Explicit zero right/bottom edges stay single-column/single-row.
"$MAKE_RASTER" "$tmpdir/col.ras" 64 16 8 W white 0 0 0 7
run_filter col "$tmpdir/col.ras" ""
expect_line col "SIZE 1 mm ,1 mm"
check_bitmap col 1 8 0xff

"$MAKE_RASTER" "$tmpdir/row.ras" 64 16 8 W white 0 0 7 0
run_filter row "$tmpdir/row.ras" ""
expect_line row "SIZE 1 mm ,1 mm"
check_bitmap row 1 1 0xff

# An all-zero image box still means the whole page.
"$MAKE_RASTER" "$tmpdir/full.ras" 64 16 8 W white 0 0 0 0
run_filter full "$tmpdir/full.ras" ""
expect_line full "SIZE 8 mm ,2 mm"
check_bitmap full 8 16 0xff

# 4. Option handling.
"$MAKE_RASTER" "$tmpdir/opts.ras" 64 16 8 W white
run_filter opts "$tmpdir/opts.ras" "roAutoDotted=True roMediaTracking=Continuous roDarkness=12 roPrintRate=4"
expect_line opts "GAP 0 mm,0 mm"
expect_line opts "DENSITY 12"
expect_line opts "SPEED 4"
expect_line opts "SETC AUTODOTTED ON"

# 5. Dark page speed/darkness reduction (more than 100 dark lines).
"$MAKE_RASTER" "$tmpdir/dark.ras" 64 120 8 W black
run_filter dark "$tmpdir/dark.ras" ""
expect_line dark "DENSITY 6"
expect_line dark "SPEED 4"
check_bitmap dark 8 120 0x00

# Dark pages still reduce speed when darkness is already at the minimum.
"$MAKE_RASTER" "$tmpdir/dark-low.ras" 64 120 8 W black
run_filter dark-low "$tmpdir/dark-low.ras" "roDarkness=1 roPrintRate=6"
expect_line dark-low "DENSITY 1"
expect_line dark-low "SPEED 4"
check_bitmap dark-low 8 120 0x00

# 6. Error paths.
if PPD="$PPD" "$FILTER" 1 user title >/dev/null 2>&1; then
  fail "bad arguments: expected non-zero exit"
fi

if PPD="$tmpdir/does-not-exist.ppd" "$FILTER" 1 user title 1 "" "$tmpdir/opts.ras" >/dev/null 2>&1; then
  fail "missing PPD: expected non-zero exit"
fi

if PPD="" "$FILTER" 1 user title 1 "" "$tmpdir/opts.ras" >/dev/null 2>&1; then
  fail "unset PPD: expected non-zero exit"
fi

"$MAKE_RASTER" "$tmpdir/wide.ras" 840 16 8 W white
if PPD="$PPD" "$FILTER" 1 user title 1 "" "$tmpdir/wide.ras" >/dev/null 2>&1; then
  fail "page wider than print head: expected non-zero exit"
fi

"$MAKE_RASTER" "$tmpdir/rgb.ras" 64 16 8 R white
if PPD="$PPD" "$FILTER" 1 user title 1 "" "$tmpdir/rgb.ras" >/dev/null 2>&1; then
  fail "unsupported color space: expected non-zero exit"
fi

# Truncated final raster line must fail instead of reusing the previous line.
size=$(wc -c < "$tmpdir/opts.ras")
dd if="$tmpdir/opts.ras" of="$tmpdir/trunc.ras" bs=1 count=$((size - 1)) 2>/dev/null
if PPD="$PPD" "$FILTER" 1 user title 1 "" "$tmpdir/trunc.ras" >/dev/null 2>&1; then
  fail "truncated raster line: expected non-zero exit"
fi

# 7. Top and bottom bitmap rows are dithered like interior rows.
for cs in W K; do
  name="gradient-$cs"
  "$MAKE_RASTER" "$tmpdir/$name.ras" 64 18 8 "$cs" gradient
  run_filter "$name" "$tmpdir/$name.ras" ""
  # Row 0 uses dither matrix row 1, as does row 16.
  "$CHECK_OUTPUT" "$tmpdir/$name.out" 8 18 --equal-rows 0 16 ||
    fail "$name: top row is not dithered consistently"
  # Row 17 uses dither matrix row 2, as does row 1.
  "$CHECK_OUTPUT" "$tmpdir/$name.out" 8 18 --equal-rows 17 1 ||
    fail "$name: bottom row is not dithered consistently"
done

echo "All tests passed."

