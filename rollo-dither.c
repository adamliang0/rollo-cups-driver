// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo dithering code.
//
// This dithering code is based (with permission) on the LPrint dithering code.
//
// Copyright © 2020-2024 by Nelu LLC.
// Copyright © 2019-2023 by Michael R Sweet.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#include "rollo-dither.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

//
// Local constants...
//

#define ROLLO_WHITE 56
#define ROLLO_BLACK 199

//
// Dither matrices...
//

static const rollo_matrix_t draft_matrix = {
    // Threshold dither
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127},
    {127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127, 127}};
static const rollo_matrix_t normal_matrix = {
    // Clustered-Dot Dither Matrix
    {96, 40, 48, 104, 140, 188, 196, 148, 97, 41, 49, 105, 141, 189, 197, 149},
    {32, 0, 8, 56, 180, 236, 244, 204, 33, 1, 9, 57, 181, 237, 245, 205},
    {88, 24, 16, 64, 172, 228, 252, 212, 89, 25, 17, 65, 173, 229, 253, 213},
    {120, 80, 72, 112, 132, 164, 220, 156, 121, 81, 73, 113, 133, 165, 221, 157},
    {136, 184, 192, 144, 100, 44, 52, 108, 137, 185, 193, 145, 101, 45, 53, 109},
    {176, 232, 240, 200, 36, 4, 12, 60, 177, 233, 241, 201, 37, 5, 13, 61},
    {168, 224, 248, 208, 92, 28, 20, 68, 169, 225, 249, 209, 93, 29, 21, 69},
    {128, 160, 216, 152, 124, 84, 76, 116, 129, 161, 217, 153, 125, 85, 77, 117},
    {98, 42, 50, 106, 142, 190, 198, 150, 99, 43, 51, 107, 143, 191, 199, 151},
    {34, 2, 10, 58, 182, 238, 246, 206, 35, 3, 11, 59, 183, 239, 247, 207},
    {90, 26, 18, 66, 174, 230, 254, 214, 91, 27, 19, 67, 175, 231, 255, 215},
    {122, 82, 74, 114, 134, 166, 222, 158, 123, 83, 75, 115, 135, 167, 223, 159},
    {138, 186, 194, 146, 102, 46, 54, 110, 139, 187, 195, 147, 103, 47, 55, 111},
    {178, 234, 242, 202, 38, 6, 14, 62, 179, 235, 243, 203, 39, 7, 15, 63},
    {170, 226, 250, 210, 94, 30, 22, 70, 171, 227, 251, 211, 95, 31, 23, 71},
    {130, 162, 218, 154, 126, 86, 78, 118, 131, 163, 219, 155, 127, 87, 79, 119}};
static const rollo_matrix_t high_matrix = {
    // Blue-noise dither array
    {111, 49, 142, 162, 113, 195, 71, 177, 201, 50, 151, 94, 66, 37, 85, 252},
    {25, 99, 239, 222, 32, 250, 148, 19, 38, 106, 220, 170, 194, 138, 13, 167},
    {125, 178, 79, 15, 65, 173, 123, 87, 213, 131, 247, 23, 116, 54, 229, 212},
    {41, 202, 152, 132, 189, 104, 53, 236, 161, 62, 1, 181, 77, 241, 147, 68},
    {2, 244, 56, 91, 230, 5, 204, 28, 187, 101, 144, 206, 33, 92, 190, 107},
    {223, 164, 114, 36, 214, 156, 139, 70, 245, 84, 226, 48, 126, 158, 17, 135},
    {83, 196, 21, 254, 76, 45, 179, 115, 12, 40, 169, 105, 253, 176, 211, 59},
    {100, 180, 145, 122, 172, 97, 235, 129, 215, 149, 199, 8, 72, 26, 238, 44},
    {232, 31, 69, 11, 205, 58, 18, 193, 88, 60, 112, 221, 140, 86, 120, 153},
    {208, 130, 243, 160, 224, 110, 34, 248, 165, 24, 234, 184, 52, 198, 171, 6},
    {108, 188, 51, 89, 137, 186, 154, 78, 47, 134, 98, 157, 35, 249, 95, 63},
    {16, 75, 219, 39, 0, 67, 228, 121, 197, 240, 3, 74, 127, 20, 227, 143},
    {246, 175, 119, 200, 251, 103, 146, 14, 209, 174, 109, 218, 192, 82, 203, 163},
    {29, 93, 150, 22, 166, 182, 55, 30, 90, 64, 42, 141, 168, 57, 117, 46},
    {216, 233, 61, 128, 81, 237, 217, 118, 159, 255, 185, 27, 242, 102, 4, 133},
    {73, 191, 9, 210, 43, 96, 7, 136, 231, 80, 10, 124, 225, 207, 155, 183}};

//
// 'rollo_dither_alloc()' - Allocate memory for a dither buffer.
//

bool                                            // O - `true` on success, `false` on error
rollo_dither_alloc(rollo_dither_t* dither,      // I - Dither buffer
                   const rollo_matrix_t m,      // I - Dither matrix
                   rollo_page_header_t* header, // I - Page header
                   cups_cspace_t out_cspace)    // I - Output color space
{
    int i, j;         // Looping vars
    int left, right;  // Image box columns
    int top, bottom;  // Image box rows
    size_t out_bytes; // Output bitmap size

    // Initialize dither buffer
    memset(dither, 0, sizeof(rollo_dither_t));

    // Validate page dimensions and pixel format...
    if (header->cupsWidth == 0 || header->cupsHeight == 0) {
        fputs("ERROR: Page has no dimensions.\n", stderr);
        return (false);
    }

    if (header->cupsBitsPerPixel != 1 && header->cupsBitsPerPixel != 8) {
        fprintf(stderr, "ERROR: Unsupported bits per pixel %u.\n", header->cupsBitsPerPixel);
        return (false);
    }

    // Adjust dithering array and compress to a range of ROLLO_WHITE to
    // ROLLO_BLACK
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++)
            dither->dither[i][j] =
                (unsigned char)((ROLLO_BLACK - ROLLO_WHITE) * m[i][j] / 255 + ROLLO_WHITE);
    }

    // Calculate margins and dimensions...
    left = header->cupsInteger[CUPS_RASTER_PWG_ImageBoxLeft];
    right = header->cupsInteger[CUPS_RASTER_PWG_ImageBoxRight];
    top = header->cupsInteger[CUPS_RASTER_PWG_ImageBoxTop];
    bottom = header->cupsInteger[CUPS_RASTER_PWG_ImageBoxBottom];

    // An all-zero image box means the whole page; any other values are
    // explicit, including a zero right or bottom edge.
    if (left == 0 && top == 0 && right == 0 && bottom == 0) {
        right = (int)header->cupsWidth - 1;
        bottom = (int)header->cupsHeight - 1;
    }

    // Clamp the image box to the page...
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= (int)header->cupsWidth)
        right = (int)header->cupsWidth - 1;
    if (bottom >= (int)header->cupsHeight)
        bottom = (int)header->cupsHeight - 1;

    if (right < left || bottom < top) {
        fputs("ERROR: Invalid image box.\n", stderr);
        return (false);
    }

    header->cupsInteger[CUPS_RASTER_PWG_ImageBoxLeft] = left;
    header->cupsInteger[CUPS_RASTER_PWG_ImageBoxRight] = right;
    header->cupsInteger[CUPS_RASTER_PWG_ImageBoxTop] = top;
    header->cupsInteger[CUPS_RASTER_PWG_ImageBoxBottom] = bottom;

    dither->in_left = (unsigned)left;
    dither->in_top = (unsigned)top;
    dither->in_bottom = (unsigned)bottom;
    dither->in_width = (unsigned)(right - left + 1);
    dither->in_height = (unsigned)(bottom - top + 1);
    dither->out_width = (dither->in_width + 7) / 8;

    if (dither->in_width > ROLLO_DOT_WIDTH) {
        fprintf(stderr, "ERROR: Page width %u exceeds print head width %u.\n", dither->in_width,
                ROLLO_DOT_WIDTH);
        return (false);
    }

    if (dither->in_height > 65536) {
        fputs("ERROR: Page too large.\n", stderr);
        return (false); // Protect against large allocations
    }

    // Calculate input/output color values
    dither->in_bpp = (unsigned char)header->cupsBitsPerPixel;

    switch (header->cupsColorSpace) {
    case CUPS_CSPACE_W:
    case CUPS_CSPACE_SW:
        dither->in_white = 255;
        break;

    case CUPS_CSPACE_K:
        dither->in_white = 0;
        break;

    default:
        fprintf(stderr, "ERROR: Unsupported color space %d.\n", (int)header->cupsColorSpace);
        return (false);
    }

    switch (out_cspace) {
    case CUPS_CSPACE_W:
    case CUPS_CSPACE_SW:
    case CUPS_CSPACE_RGB:
    case CUPS_CSPACE_SRGB:
    case CUPS_CSPACE_ADOBERGB:
        dither->out_white = 255;
        break;

    default:
        dither->out_white = 0;
        break;
    }

    // Allocate memory...
    out_bytes = (size_t)dither->out_width * dither->in_height;

    if ((dither->input[0] = calloc(4 * (size_t)dither->in_width, sizeof(unsigned char))) == NULL) {
        fputs("ERROR: Unable to allocate input buffer.\n", stderr);
        return (false);
    }

    for (i = 1; i < 4; i++)
        dither->input[i] = dither->input[0] + (size_t)i * dither->in_width;

    if ((dither->output = malloc(out_bytes)) == NULL) {
        fputs("ERROR: Unable to allocate output buffer.\n", stderr);
        free(dither->input[0]);
        memset(dither, 0, sizeof(rollo_dither_t));
        return (false);
    }

    // Start with a blank bitmap so unwritten rows (for example after
    // cancellation) do not print as solid black.
    memset(dither->output, dither->out_white ? 0xff : 0x00, out_bytes);

#ifdef DEBUG
    fprintf(stderr, "DEBUG: dither=[\n");
    for (i = 0; i < 16; i++)
        fprintf(stderr,
                "DEBUG:   [ %3u %3u %3u %3u %3u %3u %3u %3u %3u %3u %3u %3u %3u "
                "%3u %3u %3u ]\n",
                dither->dither[i][0], dither->dither[i][1], dither->dither[i][2],
                dither->dither[i][3], dither->dither[i][4], dither->dither[i][5],
                dither->dither[i][6], dither->dither[i][7], dither->dither[i][8],
                dither->dither[i][9], dither->dither[i][10], dither->dither[i][11],
                dither->dither[i][12], dither->dither[i][13], dither->dither[i][14],
                dither->dither[i][15]);
    fprintf(stderr, "DEBUG: ]\n");
    fprintf(stderr, "DEBUG: in_bottom=%u\n", dither->in_bottom);
    fprintf(stderr, "DEBUG: in_left=%u\n", dither->in_left);
    fprintf(stderr, "DEBUG: in_top=%u\n", dither->in_top);
    fprintf(stderr, "DEBUG: in_width=%u\n", dither->in_width);
    fprintf(stderr, "DEBUG: in_bpp=%u\n", dither->in_bpp);
    fprintf(stderr, "DEBUG: in_white=%u\n", dither->in_white);
    fprintf(stderr, "DEBUG: out_white=%u\n", dither->out_white);
    fprintf(stderr, "DEBUG: out_width=%u\n", dither->out_width);
#endif // DEBUG
    // Return indicating success...
    return (true);
}

//
// 'rollo_dither_finish()' - Flush the final line of a page.
//

void rollo_dither_finish(rollo_dither_t* dither) // I - Dither buffer
{
    if (dither && dither->input[0])
        rollo_dither_line(dither, dither->in_bottom + 1, NULL);
}

//
// 'rollo_dither_start()' - Start a page using the selected quality.
//

bool                                            // O - `true` on success, `false` on error
rollo_dither_start(rollo_dither_t* dither,      // I - Dither buffer
                   rollo_quality_t quality,     // I - Print quality
                   rollo_page_header_t* header, // I - Page header
                   cups_cspace_t out_cspace)    // I - Output color space
{
    switch (quality) {
    case ROLLO_QUALITY_HIGH:
        return (rollo_dither_alloc(dither, high_matrix, header, out_cspace));

    case ROLLO_QUALITY_DRAFT:
        return (rollo_dither_alloc(dither, draft_matrix, header, out_cspace));

    default:
        return (rollo_dither_alloc(dither, normal_matrix, header, out_cspace));
    }
}

//
// 'rollo_dither_free()' - Free memory for a dither buffer.
//

void rollo_dither_free(rollo_dither_t* dither) // I - Dither buffer
{
    free(dither->input[0]);
    free(dither->output);

    memset(dither, 0, sizeof(rollo_dither_t));
}

//
// 'rollo_dither_line()' - Copy and dither a line.
//
// This function copies the current line and dithers it as needed.  `true` is
// returned if the output line needs to be sent to the printer - the `output`
// member points to the output bitmap and `outwidth` specifies the bitmap width
// in bytes.
//
// Dithering is always 1 line behind the current line, so you need to call this
// function one last time in the endpage callback with `y` == `cupsHeight` to
// get the last line.
//

bool                                         // O - `true` if line dithered, `false` to skip
rollo_dither_line(rollo_dither_t* dither,    // I - Dither buffer
                  unsigned y,                // I - Input line number (starting at `0`)
                  const unsigned char* line) // I - Input line
{
    unsigned x,             // Current column
        count;              // Remaining count
    unsigned char *current, // Current line
        *prev,              // Previous line
        *next;              // Next line
    unsigned char *dline,   // Dither line
        *outptr,            // Pointer into output
        byte,               // Current byte
        bit;                // Current bit

    // Copy current input line...
    count = dither->in_width;
    next = dither->input[y & 3];

    memset(next, 0, count);

    if (line) {
        switch (dither->in_bpp) {
        case 1: // 1-bit black
            for (line += dither->in_left / 8, byte = *line++, bit = 128 >> (dither->in_left & 7);
                 count > 0; count--, next++) {
                // Convert to 8-bit black...
                if (byte & bit)
                    *next = dither->in_white ? 0 : 255;
                else
                    *next = dither->in_white ? 255 : 0;

                if (bit > 1) {
                    bit /= 2;
                } else {
                    bit = 128;
                    if (count > 1)
                        byte = *line++;
                }
            }
            break;

        case 8: // Grayscale or 8-bit black
            if (dither->in_white) {
                // Convert grayscale to black...
                for (line += dither->in_left; count > 0; count--, next++, line++) {
                    if (*line < ROLLO_WHITE)
                        *next = 255;
                    else if (*line > ROLLO_BLACK)
                        *next = 0;
                    else
                        *next = 255 - *line;
                }
            } else {
                // Copy with clamping...
                for (line += dither->in_left; count > 0; count--, next++, line++) {
                    if (*line < ROLLO_WHITE)
                        *next = 0;
                    else if (*line > ROLLO_BLACK)
                        *next = 255;
                    else
                        *next = *line;
                }
            }
            break;

        default: // Something else...
            return (false);
        }
    }

    // If we are outside the imageable area then don't dither...
    if (y < (dither->in_top + 1) || y > (dither->in_bottom + 1))
        return (false);

    // Dither...
    for (x = 0, count = dither->in_width, prev = dither->input[(y - 2) & 3],
        current = dither->input[(y - 1) & 3], next = dither->input[y & 3],
        outptr = dither->output + (y - dither->in_top - 1) * dither->out_width,
        byte = dither->out_white, bit = 128, dline = dither->dither[y & 15];
         count > 0; x++, count--, prev++, current++, next++) {
        if (*current) {
            // Not pure white/blank...
            if (*current == 255) {
                // 100% black...
                byte ^= bit;
            } else {
                // Only dither if this pixel does not border 100% white or black...
                if ((x > 0 && (current[-1] == 255 || current[-1] == 0)) ||
                    (count > 1 && (current[1] == 255 || current[1] == 0)) ||
                    (y > dither->in_top + 1 && (*prev == 255 || *prev == 0)) ||
                    (y <= dither->in_bottom && (*next == 255 || *next == 0))) {
                    // Threshold
                    if (*current > 127)
                        byte ^= bit;
                } else if (*current > dline[x & 15]) {
                    // Dither anything else
                    byte ^= bit;
                }
            }
        }

        // Next output bit...
        if (bit > 1) {
            bit /= 2;
        } else {
            *outptr++ = byte;
            byte = dither->out_white;
            bit = 128;
        }
    }

    // Save last byte of output as needed and return...
    if (bit < 128)
        *outptr = byte;

    return (true);
}
