// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo X1038 label printer driver for CUPS.
//
// Copyright © 2018-2024 by Nelu LLC.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#include <cups/cups.h>

#include "config.h"
#undef _CUPS_DEPRECATED_1_6_MSG
#define _CUPS_DEPRECATED_1_6_MSG(x)
#include <cups/ppd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "rollo-compat.h"
#include "rollo-dither.h"
#include "rollo-options.h"
#include "rollo-output.h"

//
// Globals...
//

static volatile sig_atomic_t Canceled = 0; // Non-zero if job is canceled

//
// Prototypes...
//

static void cancel_job(int sig);
static bool end_page(rollo_dither_t* dither, const rollo_options_t* options);
static void load_ppd_options(ppd_file_t* ppd, rollo_options_t* options);
static bool start_page(rollo_dither_t* dither, const rollo_options_t* options,
                       rollo_page_header_t* header);

//
// 'main()' - Main entry and processing of driver.
//

int                // O - Exit status
main(int argc,     // I - Number of command-line arguments
     char* argv[]) // I - Command-line arguments
{
    int fd;                     // File descriptor
    int num_options;            // Number of options
    cups_option_t* options;     // Options
    cups_raster_t* ras;         // Raster stream for printing
    ppd_file_t* ppd;            // PPD file
    rollo_dither_t dither;      // Dither data
    rollo_options_t rollo_options; // Printer options
    rollo_page_header_t header; // Page header from file
    unsigned page = 0;          // Current page
    unsigned y;                 // Current line
    unsigned char* line = NULL; // Line buffer
    int status = 0;             // Exit status
    const char* ppd_file;       // PPD environment variable
    struct sigaction sa;        // Signal action

    // Make sure status messages are not buffered...
    setbuf(stderr, NULL);

    // Check command-line...
    if (argc < 6 || argc > 7) {
        // We don't have the correct number of arguments; write an error message
        // and return.

        fputs("ERROR: Usage: rastertorollo job-id user title copies options [file]\n", stderr);
        return (1);
    }

    // Open the page stream...
    if (argc == 7) {
        // Read from a file...
#ifdef O_CLOEXEC
        if ((fd = open(argv[6], O_RDONLY | O_CLOEXEC)) == -1)
#else
        if ((fd = open(argv[6], O_RDONLY)) == -1)
#endif
        {
            perror("ERROR: Unable to open raster file");
            sleep(1);
            return (1);
        }
    } else {
        // Read from stdin...
        fd = 0;
    }

    if ((ras = cupsRasterOpen(fd, CUPS_RASTER_READ)) == NULL) {
        fputs("ERROR: Unable to open raster stream.\n", stderr);
        if (fd != 0)
            close(fd);
        return (1);
    }

    // Register a signal handler to eject the current label if the job is
    // canceled.
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = cancel_job;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);

    // Open the PPD file and apply options...
    num_options = cupsParseOptions(argv[5], 0, &options);

    if ((ppd_file = getenv("PPD")) == NULL || !*ppd_file) {
        fputs("ERROR: The PPD environment variable is not set.\n", stderr);
        cupsRasterClose(ras);
        if (fd != 0)
            close(fd);
        cupsFreeOptions(num_options, options);
        return (1);
    }

    if ((ppd = ppdOpenFile(ppd_file)) == NULL) {
        ppd_status_t ppd_status; // PPD error
        int linenum;             // Line number

        fputs("ERROR: The PPD file could not be opened.\n", stderr);

        ppd_status = ppdLastError(&linenum);

        fprintf(stderr, "ERROR: %s on line %d.\n", ppdErrorString(ppd_status), linenum);

        cupsRasterClose(ras);
        if (fd != 0)
            close(fd);
        cupsFreeOptions(num_options, options);

        return (1);
    }

    ppdMarkDefaults(ppd);
    cupsMarkOptions(ppd, num_options, options);
    load_ppd_options(ppd, &rollo_options);

    // Process pages as needed...
    while (cupsRasterReadHeader2(ras, &header)) {
        // Write a status message with the page number and number of copies.
        if (Canceled)
            break;

        // Start the page...
        if (!start_page(&dither, &rollo_options, &header)) {
            status = 1;
            break;
        }

        if (header.cupsBytesPerLine == 0 || header.cupsBytesPerLine > 65536 ||
            (size_t)header.cupsBytesPerLine <
                ((size_t)header.cupsWidth * header.cupsBitsPerPixel + 7) / 8) {
            fputs("ERROR: Invalid raster line size.\n", stderr);
            rollo_dither_free(&dither);
            status = 1;
            break;
        }

        if ((line = malloc(header.cupsBytesPerLine)) == NULL) {
            fputs("ERROR: Unable to allocate line buffer.\n", stderr);
            rollo_dither_free(&dither);
            status = 1;
            break;
        }

        page++;

        fprintf(stderr, "PAGE: %u 1\n", page);

        bool page_ok = true;

        // Loop for each line on the page...
        for (y = 0; y < header.cupsHeight && !Canceled; y++) {
            // Let the user know how far we have progressed...
            if ((y & 15) == 0 && header.cupsHeight > 0)
                fprintf(stderr, "ATTR: job-media-progress=%u\n",
                        (unsigned)(100 * y / header.cupsHeight));

            // Read a line of graphics...
            if (cupsRasterReadPixels(ras, line, header.cupsBytesPerLine) !=
                header.cupsBytesPerLine) {
                if (!Canceled) {
                    fputs("ERROR: Unable to read raster data.\n", stderr);
                    status = 1;
                    page_ok = false;
                }
                break;
            }

            // Write it to the printer...
            rollo_dither_line(&dither, y, line);
        }

        // Eject the page...
        if (page_ok) {
            if (!end_page(&dither, &rollo_options)) {
                status = 1;
                free(line);
                line = NULL;
                break;
            }
        } else {
            rollo_dither_free(&dither);
        }
        free(line);
        line = NULL;

        if (Canceled)
            break;
    }

    // Close the raster stream...
    cupsRasterClose(ras);
    if (fd != 0)
        close(fd);

    // Close the PPD file and free the options...
    ppdClose(ppd);
    cupsFreeOptions(num_options, options);

    return (status);
}

//
// 'cancel_job()' - Cancel the current job...
//

static void cancel_job(int sig) // I - Signal (unused)
{
    // Tell the main loop to stop...
    (void)sig;

    Canceled = 1;
}

//
// 'end_page()' - Finish a page of graphics.
//

static ssize_t file_write(void* context, const void* buffer, size_t bytes)
{
    return (ssize_t)fwrite(buffer, 1, bytes, (FILE*)context);
}

static bool end_page(rollo_dither_t* dither, const rollo_options_t* options)
{
    rollo_sink_t sink; // Output sink
    bool ok;           // Output status

    // Finalize last line...
    rollo_dither_finish(dither);

    // Write the page commands and bitmap...
    sink.context = stdout;
    sink.write = file_write;

    ok = rollo_output_page(dither, options, &sink);

    if (ok && (fflush(stdout) != 0 || ferror(stdout)))
        ok = false;

    if (!ok)
        fputs("ERROR: Unable to write page commands.\n", stderr);

    // Free memory...
    rollo_dither_free(dither);

    return (ok);
}

//
// 'load_ppd_options()' - Load the marked PPD options.
//

static void load_ppd_options(ppd_file_t* ppd, rollo_options_t* options)
{
    static const char* const names[] = {
        "cupsPrintQuality", "roMediaTracking", "roDarkness",   "roPrintRate", "roAdjustHorizontal",
        "roAdjustVertical", "roRotate",        "roAutoDotted", "roFeedOffset"};
    size_t i;
    ppd_choice_t* choice;

    rollo_options_init(options);

    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if ((choice = ppdFindMarkedChoice(ppd, names[i])) != NULL)
            rollo_options_set(options, names[i], choice->choice);
    }
}

//
// 'start_page()' - Start a page of graphics.
//

static bool                             // O - `true` on success, `false` on failure
start_page(rollo_dither_t* dither, // I - Dither buffer
           const rollo_options_t* options, // I - Printer options
           rollo_page_header_t* header) // I - Page header
{
    return (rollo_dither_start(dither, options->quality, header, CUPS_CSPACE_W));
}
