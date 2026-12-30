// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo X1038 printer command output.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#include "rollo-output.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

//
// Local functions...
//

static bool sink_write(rollo_sink_t* sink, const void* buffer, size_t bytes);
static bool write_command(rollo_sink_t* sink, const char* format, ...);

//
// 'rollo_output_page()' - Write the printer commands and bitmap for a page.
//

bool rollo_output_page(const rollo_dither_t* dither, // I - Dither buffer
                       const rollo_options_t* options, // I - Printer options
                       rollo_sink_t* sink) // I - Output sink
{
    unsigned dark_count,                 // Number of dark pixels on line
        dark_lines = 0;                  // Number of consecutive dark lines
    bool dark_page = false;              // Is this a dark page?
    int darkness,                        // Print darkness
        speed;                           // Print speed
    unsigned x, y;                       // Current coordinates
    const unsigned char* outptr;         // Pointer into output buffer
    static const unsigned char counts[16] = // Black (0) pixel counts for 4 bits
        {
            4, // 0000
            3, // 0001
            3, // 0010
            2, // 0011
            3, // 0100
            2, // 0101
            2, // 0110
            1, // 0111
            3, // 1000
            2, // 1001
            2, // 1010
            1, // 1011
            2, // 1100
            1, // 1101
            1, // 1110
            0  // 1111
        };

    if (!dither || !options || !sink || !sink->write)
        return (false);

    darkness = options->darkness;
    speed = options->print_rate;

    // Look for a series of dark lines - the X1038 power adapter doesn't put
    // out enough current to print 100% black at full speed...
    for (outptr = dither->output, y = dither->in_height; y > 0; y--) {
        for (x = dither->out_width, dark_count = 0; x > 0; x--, outptr++)
            dark_count += counts[*outptr >> 4] + counts[*outptr & 15];

        if (dark_count >= (6 * dither->out_width)) {
            dark_lines++;

            if (dark_lines > 100) {
                dark_page = true;
                break;
            }
        } else {
            dark_lines = 0;
        }
    }

    if (dark_page && speed > 2) {
        // Reduce print speed (and darkness, if possible) to print dark page...
#ifdef DEBUG
        fputs("DEBUG: Dark label, reduced print speed/darkness.\n", stderr);
#endif // DEBUG
        speed -= 2;
        if (darkness >= 2)
            darkness -= 2;
    } else {
        // Print at full speed...
#ifdef DEBUG
        fputs("DEBUG: Normal label, full print speed/darkness.\n", stderr);
#endif // DEBUG
    }

    // Initialize page...
    if (!write_command(sink, "SIZE %u mm ,%u mm\n", dither->out_width,
                       (dither->in_height + 7) / 8) ||
        !write_command(sink, "REFERENCE %d,%d\n", 8 * options->adjust_h_mm,
                       8 * options->adjust_v_mm) ||
        !write_command(sink, "DIRECTION %d,0\n", options->rotate))
        return (false);

    switch (options->media_tracking) {
    case ROLLO_MEDIA_TRACKING_CONTINUOUS:
        if (!write_command(sink, "GAP 0 mm,0 mm\n"))
            return (false);
        break;

    case ROLLO_MEDIA_TRACKING_BLINE:
        if (!write_command(sink, "BLINE 3 mm,0 mm\n"))
            return (false);
        break;

    default:
        if (!write_command(sink, "GAP 3 mm,0 mm\n"))
            return (false);
        break;
    }

    if (!write_command(sink, "OFFSET %d mm\n", options->feed_offset_mm) ||
        !write_command(sink, "DENSITY %d\n", darkness) ||
        !write_command(sink, "SPEED %d\n", speed) ||
        !write_command(sink, "SETC AUTODOTTED %s\n", options->auto_dotted ? "ON" : "OFF") ||
        !write_command(sink, "SETC PAUSEKEY ON\n") ||
        !write_command(sink, "SETC WATERMARK OFF\n") || !write_command(sink, "CLS\n") ||
        !write_command(sink, "BITMAP 0,0,%u,%u,1,", dither->out_width, dither->in_height))
        return (false);

    if (!sink_write(sink, dither->output, (size_t)dither->out_width * dither->in_height))
        return (false);

    // Eject page...
    return (write_command(sink, "PRINT 1,1\n"));
}

//
// 'sink_write()' - Write bytes to the output sink.
//

static bool sink_write(rollo_sink_t* sink, // I - Output sink
                       const void* buffer, // I - Data to write
                       size_t bytes)       // I - Number of bytes
{
    ssize_t written;

    if (bytes == 0)
        return (true);

    written = sink->write(sink->context, buffer, bytes);

    return (written >= 0 && (size_t)written == bytes);
}

//
// 'write_command()' - Format and write a printer command.
//

static bool write_command(rollo_sink_t* sink, // I - Output sink
                          const char* format, // I - Printf-style format
                          ...)                // I - Additional arguments
{
    char buffer[256]; // Command buffer
    int length;       // Length of command
    va_list ap;       // Argument pointer

    va_start(ap, format);
    length = vsnprintf(buffer, sizeof(buffer), format, ap);
    va_end(ap);

    if (length < 0 || (size_t)length >= sizeof(buffer))
        return (false);

    return (sink_write(sink, buffer, (size_t)length));
}
