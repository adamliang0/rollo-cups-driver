// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo PAPPL printer application.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#include "config.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <unistd.h>

#include "rollo-dither.h"
#include "rollo-options.h"
#include "rollo-output.h"
#include "rollo-pappl.h"

#define ROLLO_DRIVER_NAME "rollo-x1038"
#define ROLLO_DEVICE_ID "MFG:Printer;CMD:XPP,XL;MDL:ThermalPrinter;"

//
// Media sizes supported by the Rollo X1038...
//

static const char* const rollo_media[] = {
    "na_index-4x6_4x6in",          // 4 x 6 inch label
    "custom_4x8in_4x8in",          // 4 x 8 inch label
    "custom_2x1in_2x1in",          // 2 x 1 inch label
    "custom_round108_1.5x1.5in",   // 1.5 inch round label
    "custom_round144_2x2in",       // 2 inch round label
    "custom_min_0.5x0.5in",        // Minimum custom label
    "custom_max_4.083x78.75in"     // Maximum custom label
};

//
// Media types...
//

static const char* const rollo_types[] = {"labels", "continuous", "labels-continuous"};

//
// Job state...
//

typedef struct rollo_job_s {
    rollo_options_t options;
    rollo_dither_t dither;
    bool page_active;
} rollo_job_t;

static bool rollo_printfile_cb(pappl_job_t* job, int doc_number, pappl_pr_options_t* options,
                               pappl_device_t* device);
static bool rollo_rstartjob_cb(pappl_job_t* job, pappl_pr_options_t* options,
                               pappl_device_t* device);
static bool rollo_rstartpage_cb(pappl_job_t* job, pappl_pr_options_t* options,
                                pappl_device_t* device, unsigned page);
static bool rollo_rwriteline_cb(pappl_job_t* job, pappl_pr_options_t* options,
                                pappl_device_t* device, unsigned y,
                                const unsigned char* line);
static bool rollo_rendpage_cb(pappl_job_t* job, pappl_pr_options_t* options,
                              pappl_device_t* device, unsigned page);
static bool rollo_rendjob_cb(pappl_job_t* job, pappl_pr_options_t* options,
                             pappl_device_t* device);

//
// 'rollo_contains_ci()' - Case-insensitive substring search.
//

static bool rollo_contains_ci(const char* haystack, const char* needle)
{
    size_t length;

    if (!haystack || !needle || !*needle)
        return (false);

    length = strlen(needle);

    for (; *haystack; haystack++) {
        if (!strncasecmp(haystack, needle, length))
            return (true);
    }

    return (false);
}

//
// 'rollo_setup_media()' - Fill a media collection from a PWG media name.
//

static void rollo_setup_media(pappl_media_col_t* media, const char* size_name,
                              const char* source, const char* type,
                              pappl_media_tracking_t tracking)
{
    pwg_media_t* pwg = pwgMediaForPWG(size_name);

    memset(media, 0, sizeof(*media));

    cupsCopyString(media->size_name, pwg ? pwg->pwg : size_name, sizeof(media->size_name));
    cupsCopyString(media->source, source, sizeof(media->source));
    cupsCopyString(media->type, type, sizeof(media->type));

    media->tracking = tracking;

    if (pwg) {
        media->size_width = pwg->width;
        media->size_length = pwg->length;
    }
}

//
// 'rollo_pappl_autoadd()' - Auto-add supported Rollo printers.
//

const char* rollo_pappl_autoadd(const char* device_info, const char* device_uri,
                                const char* device_id, void* data)
{
    cups_option_t* did = NULL;
    size_t num_did = 0;
    const char* mfg;
    const char* mdl;
    const char* cmd;
    const char* ret = NULL;

    (void)device_info;
    (void)device_uri;
    (void)data;

    if (!device_id || !*device_id)
        return (NULL);

    num_did = papplDeviceParseID(device_id, &did);
    mfg = cupsGetOption("MFG", num_did, did);
    mdl = cupsGetOption("MDL", num_did, did);
    cmd = cupsGetOption("CMD", num_did, did);

    if (rollo_contains_ci(mfg, "Rollo") || rollo_contains_ci(mdl, "ThermalPrinter") ||
        rollo_contains_ci(cmd, "XPP"))
        ret = ROLLO_DRIVER_NAME;

    if (num_did > 0)
        cupsFreeOptions(num_did, did);

    return (ret);
}

//
// 'rollo_pappl_options()' - Convert PAPPL options to Rollo options.
//

bool rollo_pappl_options(const pappl_pr_options_t* pappl, rollo_options_t* options)
{
    size_t i;

    if (!pappl || !options)
        return (false);

    rollo_options_init(options);

    switch (pappl->print_quality) {
    case IPP_QUALITY_DRAFT:
        rollo_options_set(options, "cupsPrintQuality", "Draft");
        break;

    case IPP_QUALITY_HIGH:
        rollo_options_set(options, "cupsPrintQuality", "High");
        break;

    default:
        rollo_options_set(options, "cupsPrintQuality", "Normal");
        break;
    }

    // Apply vendor options last so explicit IPP attributes override defaults...
    for (i = 0; i < pappl->num_vendor; i++) {
        if (pappl->vendor[i].name && pappl->vendor[i].value)
            rollo_options_set(options, pappl->vendor[i].name, pappl->vendor[i].value);
    }

    return (true);
}

//
// 'rollo_pappl_driver_cb()' - Configure the Rollo driver.
//

bool rollo_pappl_driver_cb(pappl_system_t* system, const char* driver_name,
                           const char* device_uri, const char* device_id,
                           pappl_pr_driver_data_t* driver_data, ipp_t** driver_attrs,
                           void* data)
{
    static const int darkness[] = {0, 15};
    static const int print_rates[] = {1, 8};
    static const int offsets[] = {1, 20};
    static const int rotations[] = {0, 3};
    static const char* const tracking[] = {"Continuous", "Gap", "BLine"};
    size_t i;

    (void)device_uri;
    (void)device_id;
    (void)data;

    if (!driver_name || !driver_data || !driver_attrs) {
        if (system)
            papplLog(system, PAPPL_LOGLEVEL_ERROR, "Driver callback called without required information.");
        return (false);
    }

    if (strcmp(driver_name, ROLLO_DRIVER_NAME)) {
        if (system)
            papplLog(system, PAPPL_LOGLEVEL_ERROR, "Unsupported driver name '%s'.", driver_name);
        return (false);
    }

    driver_data->printfile_cb = rollo_printfile_cb;
    driver_data->rendjob_cb = rollo_rendjob_cb;
    driver_data->rendpage_cb = rollo_rendpage_cb;
    driver_data->rstartjob_cb = rollo_rstartjob_cb;
    driver_data->rstartpage_cb = rollo_rstartpage_cb;
    driver_data->rwriteline_cb = rollo_rwriteline_cb;
    driver_data->format = "image/pwg-raster";

    driver_data->make_and_model[0] = '\0';
    cupsCopyString(driver_data->make_and_model, "Rollo X1038 Label Printer",
                   sizeof(driver_data->make_and_model));
    driver_data->ppm = 40;
    driver_data->kind = PAPPL_KIND_LABEL | PAPPL_KIND_ROLL;

    driver_data->orient_default = IPP_ORIENT_NONE;
    driver_data->quality_default = IPP_QUALITY_NORMAL;
    driver_data->color_supported = PAPPL_COLOR_MODE_AUTO | PAPPL_COLOR_MODE_AUTO_MONOCHROME |
                                   PAPPL_COLOR_MODE_MONOCHROME;
    driver_data->color_default = PAPPL_COLOR_MODE_MONOCHROME;
    driver_data->raster_types = PAPPL_RASTER_TYPE_SGRAY_8;

    driver_data->num_resolution = 1;
    driver_data->x_resolution[0] = 203;
    driver_data->y_resolution[0] = 203;
    driver_data->x_default = 203;
    driver_data->y_default = 203;

    driver_data->borderless = true;
    driver_data->left_right = 0;
    driver_data->bottom_top = 0;

    driver_data->num_media = (int)(sizeof(rollo_media) / sizeof(rollo_media[0]));
    for (i = 0; i < sizeof(rollo_media) / sizeof(rollo_media[0]); i++)
        driver_data->media[i] = rollo_media[i];

    driver_data->num_type = (int)(sizeof(rollo_types) / sizeof(rollo_types[0]));
    for (i = 0; i < sizeof(rollo_types) / sizeof(rollo_types[0]); i++)
        driver_data->type[i] = rollo_types[i];

    driver_data->num_source = 1;
    driver_data->source[0] = "main-roll";

    rollo_setup_media(&driver_data->media_default, "na_index-4x6_4x6in", "main-roll",
                      "labels", PAPPL_MEDIA_TRACKING_GAP);
    driver_data->media_ready[0] = driver_data->media_default;

    // Vendor options mirror the PPD options...
    driver_data->vendor[driver_data->num_vendor++] = "roMediaTracking";
    driver_data->vendor[driver_data->num_vendor++] = "roDarkness";
    driver_data->vendor[driver_data->num_vendor++] = "roPrintRate";
    driver_data->vendor[driver_data->num_vendor++] = "roAdjustHorizontal";
    driver_data->vendor[driver_data->num_vendor++] = "roAdjustVertical";
    driver_data->vendor[driver_data->num_vendor++] = "roRotate";
    driver_data->vendor[driver_data->num_vendor++] = "roAutoDotted";
    driver_data->vendor[driver_data->num_vendor++] = "roFeedOffset";

    *driver_attrs = ippNew();

    ippAddString(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_KEYWORD, "roMediaTracking-default",
                 NULL, "Gap");
    ippAddStrings(*driver_attrs, IPP_TAG_PRINTER, IPP_CONST_TAG(IPP_TAG_KEYWORD),
                  "roMediaTracking-supported", (int)(sizeof(tracking) / sizeof(tracking[0])),
                  NULL, tracking);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roDarkness-default", 8);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roDarkness-supported", darkness[0], darkness[1]);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roPrintRate-default", 6);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roPrintRate-supported", print_rates[0],
                print_rates[1]);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roAdjustHorizontal-default",
                  0);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roAdjustHorizontal-supported", -offsets[1],
                offsets[1]);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roAdjustVertical-default",
                  0);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roAdjustVertical-supported", -offsets[1],
                offsets[1]);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roRotate-default", 0);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roRotate-supported", rotations[0], rotations[1]);

    ippAddBoolean(*driver_attrs, IPP_TAG_PRINTER, "roAutoDotted-default", 0);
    ippAddBoolean(*driver_attrs, IPP_TAG_PRINTER, "roAutoDotted-supported", 1);

    ippAddInteger(*driver_attrs, IPP_TAG_PRINTER, IPP_TAG_INTEGER, "roFeedOffset-default", 0);
    ippAddRange(*driver_attrs, IPP_TAG_PRINTER, "roFeedOffset-supported", -offsets[1],
                offsets[1]);

    return (true);
}

//
// 'rollo_get_state()' - Get or allocate the per-job state.
//

static rollo_job_t* rollo_get_state(pappl_job_t* job)
{
    rollo_job_t* state = papplJobGetData(job);

    if (!state) {
        if ((state = calloc(1, sizeof(rollo_job_t))) != NULL)
            papplJobSetData(job, state);
    }

    return (state);
}

//
// 'rollo_free_state()' - Free the per-job state.
//

static void rollo_free_state(pappl_job_t* job)
{
    rollo_job_t* state = papplJobGetData(job);

    if (!state)
        return;

    if (state->page_active)
        rollo_dither_free(&state->dither);

    free(state);
    papplJobSetData(job, NULL);
}

//
// 'rollo_device_write()' - Write all bytes to the PAPPL device.
//

static ssize_t rollo_device_write(void* context, const void* buffer, size_t bytes)
{
    pappl_device_t* device = context;
    const unsigned char* ptr = buffer;
    size_t total = 0;

    while (total < bytes) {
        ssize_t n = papplDeviceWrite(device, ptr + total, bytes - total);

        if (n <= 0)
            return ((ssize_t)total);

        total += (size_t)n;
    }

    return ((ssize_t)total);
}

//
// 'rollo_printfile_cb()' - Print a raw PWG raster file.
//

static bool rollo_printfile_cb(pappl_job_t* job, int doc_number, pappl_pr_options_t* options,
                               pappl_device_t* device)
{
    const char* filename = papplJobGetDocumentFilename(job, doc_number);
    int fd = -1;
    cups_raster_t* ras = NULL;
    cups_page_header_t header;
    unsigned char* line = NULL;
    unsigned page = 0;
    bool ret = false;
    rollo_job_t* state;

    if (!filename) {
        papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "No document filename.");
        return (false);
    }

    if ((fd = open(filename, O_RDONLY)) < 0) {
        papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to open '%s': %s", filename,
                    strerror(errno));
        return (false);
    }

    if ((ras = cupsRasterOpen(fd, CUPS_RASTER_READ)) == NULL) {
        papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to open raster file '%s': %s", filename,
                    cupsGetErrorString());
        goto done;
    }

    state = rollo_get_state(job);
    if (!state) {
        papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to allocate job state.");
        goto done;
    }

    while (!papplJobIsCanceled(job) && cupsRasterReadHeader(ras, &header)) {
        page++;

        if (header.cupsBytesPerLine == 0 ||
            (line = malloc(header.cupsBytesPerLine)) == NULL) {
            papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to allocate raster line.");
            goto done;
        }

        if (state->page_active) {
            rollo_dither_free(&state->dither);
            state->page_active = false;
        }

        if (!rollo_pappl_options(options, &state->options) ||
            !rollo_dither_start(&state->dither, state->options.quality, &header,
                                CUPS_CSPACE_W)) {
            free(line);
            line = NULL;
            goto done;
        }

        state->page_active = true;

        for (unsigned y = 0; y < header.cupsHeight; y++) {
            if (cupsRasterReadPixels(ras, line, header.cupsBytesPerLine) !=
                header.cupsBytesPerLine) {
                papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to read raster line %u of page %u.",
                            y, page);
                free(line);
                line = NULL;
                goto done;
            }

            rollo_dither_line(&state->dither, y, line);
        }

        free(line);
        line = NULL;

        rollo_dither_finish(&state->dither);

        {
            rollo_sink_t sink;

            sink.context = device;
            sink.write = rollo_device_write;

            if (!rollo_output_page(&state->dither, &state->options, &sink)) {
                rollo_dither_free(&state->dither);
                state->page_active = false;
                goto done;
            }

            papplDeviceFlush(device);
        }

        rollo_dither_free(&state->dither);
        state->page_active = false;
    }

    if (papplJobIsCanceled(job))
        goto done;

    ret = true;

done:
    free(line);

    if (ras)
        cupsRasterClose(ras);

    if (fd >= 0)
        close(fd);

    return (ret);
}

//
// 'rollo_rstartjob_cb()' - Start a job.
//

static bool rollo_rstartjob_cb(pappl_job_t* job, pappl_pr_options_t* options,
                               pappl_device_t* device)
{
    rollo_job_t* state = rollo_get_state(job);

    (void)options;
    (void)device;

    if (!state)
        return (false);

    if (state->page_active) {
        rollo_dither_free(&state->dither);
        state->page_active = false;
    }

    rollo_options_init(&state->options);
    return (true);
}

//
// 'rollo_rstartpage_cb()' - Start a raster page.
//

static bool rollo_rstartpage_cb(pappl_job_t* job, pappl_pr_options_t* options,
                                pappl_device_t* device, unsigned page)
{
    rollo_job_t* state = rollo_get_state(job);

    (void)device;
    (void)page;

    if (!state)
        return (false);

    if (state->page_active) {
        rollo_dither_free(&state->dither);
        state->page_active = false;
    }

    if (!rollo_pappl_options(options, &state->options))
        return (false);

    if (!rollo_dither_start(&state->dither, state->options.quality, &options->header,
                            CUPS_CSPACE_W)) {
        state->page_active = false;
        return (false);
    }

    state->page_active = true;
    return (true);
}

//
// 'rollo_rwriteline_cb()' - Process a raster line.
//

static bool rollo_rwriteline_cb(pappl_job_t* job, pappl_pr_options_t* options,
                                pappl_device_t* device, unsigned y,
                                const unsigned char* line)
{
    rollo_job_t* state = papplJobGetData(job);

    (void)options;
    (void)device;

    if (!state || !state->page_active || !line)
        return (false);

    rollo_dither_line(&state->dither, y, line);
    return (true);
}

//
// 'rollo_rendpage_cb()' - Finish a raster page.
//

static bool rollo_rendpage_cb(pappl_job_t* job, pappl_pr_options_t* options,
                              pappl_device_t* device, unsigned page)
{
    rollo_job_t* state = papplJobGetData(job);
    rollo_sink_t sink;
    bool ok;

    (void)options;
    (void)page;

    if (!state || !state->page_active)
        return (false);

    rollo_dither_finish(&state->dither);

    sink.context = device;
    sink.write = rollo_device_write;

    ok = rollo_output_page(&state->dither, &state->options, &sink);

    if (ok)
        papplDeviceFlush(device);

    rollo_dither_free(&state->dither);
    state->page_active = false;

    if (!ok)
        papplLogJob(job, PAPPL_LOGLEVEL_ERROR, "Unable to write page commands.");

    return (ok);
}

//
// 'rollo_rendjob_cb()' - Finish a job.
//

static bool rollo_rendjob_cb(pappl_job_t* job, pappl_pr_options_t* options,
                             pappl_device_t* device)
{
    (void)options;
    (void)device;

    rollo_free_state(job);
    return (true);
}

//
// 'rollo_pappl_main()' - Run the printer application.
//

#ifndef ROLLO_PAPPL_NO_MAIN

static pappl_pr_driver_t rollo_drivers[] = {
    {ROLLO_DRIVER_NAME, "Rollo X1038 Label Printer", ROLLO_DEVICE_ID, NULL}};

int main(int argc, char* argv[])
{
    return (papplMainloop(
        argc, argv, ROLLO_VERSION, NULL, sizeof(rollo_drivers) / sizeof(rollo_drivers[0]),
        rollo_drivers, rollo_pappl_autoadd, rollo_pappl_driver_cb, NULL, NULL, NULL, NULL,
        NULL));
}

#endif // !ROLLO_PAPPL_NO_MAIN
