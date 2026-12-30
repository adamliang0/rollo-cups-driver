// SPDX-License-Identifier: GPL-3.0-only
//
// Unit tests for the Rollo PAPPL printer application.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rollo-dither.h"
#include "rollo-options.h"
#include "rollo-pappl.h"

//
// Test helpers...
//

static int failures = 0;

#define CHECK(expr)                                                              \
    do {                                                                         \
        if (!(expr)) {                                                           \
            fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #expr);     \
            failures++;                                                          \
        }                                                                        \
    } while (0)

static ipp_attribute_t* find_attr(ipp_t* attrs, const char* name)
{
    return ippFindAttribute(attrs, name, IPP_TAG_ZERO);
}

static void check_range(ipp_t* attrs, const char* name, int expected_lower, int expected_upper)
{
    ipp_attribute_t* attr = find_attr(attrs, name);
    int lower = 0, upper = 0;

    if (attr)
        lower = ippGetRange(attr, 0, &upper);

    CHECK(attr != NULL);
    CHECK(lower == expected_lower && upper == expected_upper);
}

//
// Test driver callback metadata and defaults...
//

static void test_driver_cb(void)
{
    pappl_pr_driver_data_t data;
    ipp_t* attrs = NULL;
    ipp_attribute_t* attr;
    size_t i;

    memset(&data, 0, sizeof(data));

    CHECK(rollo_pappl_driver_cb(NULL, "not-a-rollo", "", "", &data, &attrs, NULL) == false);
    CHECK(rollo_pappl_driver_cb(NULL, "rollo-x1038", "", "MFG:Printer;", &data, &attrs, NULL) ==
          true);
    CHECK(attrs != NULL);

    CHECK(data.printfile_cb != NULL);
    CHECK(data.rstartjob_cb != NULL);
    CHECK(data.rstartpage_cb != NULL);
    CHECK(data.rwriteline_cb != NULL);
    CHECK(data.rendpage_cb != NULL);
    CHECK(data.rendjob_cb != NULL);
    CHECK(data.format && !strcmp(data.format, "image/pwg-raster"));
    CHECK(data.raster_types == PAPPL_RASTER_TYPE_SGRAY_8);
    CHECK(data.color_default == PAPPL_COLOR_MODE_MONOCHROME);
    CHECK(data.x_default == 203 && data.y_default == 203);
    CHECK(data.num_media == 7);
    CHECK(data.num_source == 1 && !strcmp(data.source[0], "main-roll"));
    CHECK(!strcmp(data.media_default.size_name, "na_index-4x6_4x6in"));
    CHECK(data.media_default.size_width > 0 && data.media_default.size_length > 0);

    for (i = 0; i < data.num_media; i++) {
        CHECK(data.media[i] != NULL);
        CHECK(pwgMediaForPWG(data.media[i]) != NULL);
    }

    attr = find_attr(attrs, "roDarkness-default");
    CHECK(attr != NULL && ippGetInteger(attr, 0) == 8);
    attr = find_attr(attrs, "roDarkness-supported");
    check_range(attrs, "roDarkness-supported", 0, 15);
    attr = find_attr(attrs, "roMediaTracking-default");
    CHECK(attr != NULL && !strcmp(ippGetString(attr, 0, NULL), "Gap"));
    attr = find_attr(attrs, "roMediaTracking-supported");
    CHECK(attr != NULL && ippGetCount(attr) == 3);
    attr = find_attr(attrs, "roAutoDotted-supported");
    CHECK(attr != NULL && ippGetBoolean(attr, 0));
    attr = find_attr(attrs, "roRotate-supported");
    check_range(attrs, "roRotate-supported", 0, 3);
    attr = find_attr(attrs, "roFeedOffset-supported");
    check_range(attrs, "roFeedOffset-supported", -20, 20);

    ippDelete(attrs);
}

//
// Test option conversion from PAPPL job options...
//

static void test_options(void)
{
    pappl_pr_options_t pappl_options;
    rollo_options_t options;
    cups_option_t* vendor = NULL;
    size_t num_vendor = 0;

    memset(&pappl_options, 0, sizeof(pappl_options));
    pappl_options.print_quality = IPP_QUALITY_HIGH;

    num_vendor = cupsAddOption("roMediaTracking", "Continuous", num_vendor, &vendor);
    num_vendor = cupsAddOption("roDarkness", "12", num_vendor, &vendor);
    num_vendor = cupsAddOption("roPrintRate", "4", num_vendor, &vendor);
    num_vendor = cupsAddOption("roAdjustHorizontal", "-3", num_vendor, &vendor);
    num_vendor = cupsAddOption("roAdjustVertical", "2", num_vendor, &vendor);
    num_vendor = cupsAddOption("roRotate", "1", num_vendor, &vendor);
    num_vendor = cupsAddOption("roAutoDotted", "true", num_vendor, &vendor);
    num_vendor = cupsAddOption("roFeedOffset", "-5", num_vendor, &vendor);

    pappl_options.num_vendor = num_vendor;
    pappl_options.vendor = vendor;

    CHECK(rollo_pappl_options(&pappl_options, &options));
    CHECK(options.quality == ROLLO_QUALITY_HIGH);
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_CONTINUOUS);
    CHECK(options.darkness == 12);
    CHECK(options.print_rate == 4);
    CHECK(options.adjust_h_mm == -3);
    CHECK(options.adjust_v_mm == 2);
    CHECK(options.rotate == 1);
    CHECK(options.auto_dotted == true);
    CHECK(options.feed_offset_mm == -5);

    cupsFreeOptions(num_vendor, vendor);

    // Defaults when no vendor options are present...
    memset(&pappl_options, 0, sizeof(pappl_options));
    pappl_options.print_quality = IPP_QUALITY_NORMAL;
    CHECK(rollo_pappl_options(&pappl_options, &options));
    CHECK(options.quality == ROLLO_QUALITY_NORMAL);
    CHECK(options.darkness == ROLLO_DEFAULT_DARKNESS);
    CHECK(options.print_rate == ROLLO_DEFAULT_PRINT_RATE);
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_GAP);
    CHECK(options.auto_dotted == false);

    pappl_options.print_quality = IPP_QUALITY_DRAFT;
    CHECK(rollo_pappl_options(&pappl_options, &options));
    CHECK(options.quality == ROLLO_QUALITY_DRAFT);
}

//
// Test device ID auto-add matching...
//

static void test_autoadd(void)
{
    CHECK(rollo_pappl_autoadd("", "", "MFG:Printer;CMD:XPP,XL;MDL:ThermalPrinter;", NULL) != NULL);
    CHECK(rollo_pappl_autoadd("", "", "MFG:Rollo;MDL:X1038;", NULL) != NULL);
    CHECK(rollo_pappl_autoadd("", "", "MFG:Acme;MDL:Printer;", NULL) == NULL);
    CHECK(rollo_pappl_autoadd("", "", NULL, NULL) == NULL);
}

//
// Test that quality selection still allocates and dithers...
//

static void test_dither_start(void)
{
    cups_page_header_t header;
    unsigned char line[64];
    rollo_dither_t dither;

    memset(&header, 0, sizeof(header));
    header.cupsWidth = 64;
    header.cupsHeight = 18;
    header.cupsBitsPerPixel = 8;
    header.cupsColorSpace = CUPS_CSPACE_W;
    header.cupsBytesPerLine = 64;

    memset(line, 128, sizeof(line));

    CHECK(rollo_dither_start(&dither, ROLLO_QUALITY_DRAFT, &header, CUPS_CSPACE_W));
    for (unsigned y = 0; y < header.cupsHeight; y++) {
        bool expected = y > 0;
        CHECK(rollo_dither_line(&dither, y, line) == expected);
    }
    rollo_dither_finish(&dither);
    CHECK(dither.output != NULL);
    rollo_dither_free(&dither);

    memset(&header, 0, sizeof(header));
    header.cupsWidth = 64;
    header.cupsHeight = 18;
    header.cupsBitsPerPixel = 8;
    header.cupsColorSpace = CUPS_CSPACE_W;
    header.cupsBytesPerLine = 64;

    CHECK(rollo_dither_start(&dither, ROLLO_QUALITY_HIGH, &header, CUPS_CSPACE_W));
    for (unsigned y = 0; y < header.cupsHeight; y++) {
        bool expected = y > 0;
        CHECK(rollo_dither_line(&dither, y, line) == expected);
    }
    rollo_dither_finish(&dither);
    CHECK(dither.output != NULL);
    rollo_dither_free(&dither);
}

int main(void)
{
    test_driver_cb();
    test_options();
    test_autoadd();
    test_dither_start();

    if (failures) {
        fprintf(stderr, "%d test(s) failed.\n", failures);
        return (EXIT_FAILURE);
    }

    puts("All PAPPL tests passed.");
    return (EXIT_SUCCESS);
}
