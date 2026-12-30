// SPDX-License-Identifier: GPL-3.0-only
//
// Create a synthetic CUPS raster page for testing.
//
// Usage: make-raster FILE WIDTH HEIGHT BPP W|K|R white|black|gradient [LEFT TOP
// RIGHT BOTTOM]
//
// CSPACE is W, K, or R; PATTERN is white, black, or gradient.
//

#include <cups/raster.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"

int main(int argc, char* argv[]) {
    const char *path, *cspace, *pattern;
    unsigned width, height, bpp, numcolors;
    int left = 0, top = 0, right, bottom;
    int fd;
    cups_raster_t* ras;
    cups_page_header2_t header;
    unsigned char* line;
    size_t linebytes;
    unsigned x, y;

    if (argc != 7 && argc != 11) {
        fputs("Usage: make-raster FILE WIDTH HEIGHT BPP W|K white|black|gradient "
              "[LEFT TOP RIGHT "
              "BOTTOM]\n",
              stderr);
        return (1);
    }

    path = argv[1];
    width = (unsigned)strtoul(argv[2], NULL, 10);
    height = (unsigned)strtoul(argv[3], NULL, 10);
    bpp = (unsigned)strtoul(argv[4], NULL, 10);
    cspace = argv[5];
    pattern = argv[6];
    numcolors = !strcmp(cspace, "R") ? 3 : 1;

    if (argc == 11) {
        left = atoi(argv[7]);
        top = atoi(argv[8]);
        right = atoi(argv[9]);
        bottom = atoi(argv[10]);
    } else {
        right = (int)width - 1;
        bottom = (int)height - 1;
    }

    if (width == 0 || height == 0 || (bpp != 1 && bpp != 8)) {
        fputs("make-raster: invalid dimensions or bits per pixel\n", stderr);
        return (1);
    }

    if ((fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) {
        perror("make-raster: open");
        return (1);
    }

    if ((ras = cupsRasterOpen(fd, CUPS_RASTER_WRITE)) == NULL) {
        fputs("make-raster: unable to open raster stream\n", stderr);
        close(fd);
        return (1);
    }

    linebytes = (size_t)((width * bpp * numcolors + 7) / 8);
    if ((line = calloc(1, linebytes)) == NULL) {
        fputs("make-raster: out of memory\n", stderr);
        cupsRasterClose(ras);
        close(fd);
        return (1);
    }

    memset(&header, 0, sizeof(header));
    header.cupsWidth = width;
    header.cupsHeight = height;
    header.cupsBitsPerPixel = bpp * numcolors;
    header.cupsBitsPerColor = bpp;
    header.cupsColorSpace = !strcmp(cspace, "K")   ? CUPS_CSPACE_K
                            : !strcmp(cspace, "R") ? CUPS_CSPACE_RGB
                                                   : CUPS_CSPACE_W;
    header.cupsColorOrder = CUPS_ORDER_CHUNKED;
    header.cupsNumColors = numcolors;
    header.cupsBytesPerLine = (unsigned)linebytes;
    header.HWResolution[0] = 203;
    header.HWResolution[1] = 203;
    header.cupsInteger[CUPS_RASTER_PWG_ImageBoxLeft] = left;
    header.cupsInteger[CUPS_RASTER_PWG_ImageBoxTop] = top;
    header.cupsInteger[CUPS_RASTER_PWG_ImageBoxRight] = right;
    header.cupsInteger[CUPS_RASTER_PWG_ImageBoxBottom] = bottom;

    if (!cupsRasterWriteHeader2(ras, &header)) {
        fputs("make-raster: unable to write header\n", stderr);
        free(line);
        cupsRasterClose(ras);
        close(fd);
        return (1);
    }

    for (y = 0; y < height; y++) {
        if (bpp == 8) {
            for (x = 0; x < width; x++) {
                unsigned c;

                for (c = 0; c < numcolors; c++) {
                    if (!strcmp(pattern, "white"))
                        line[x * numcolors + c] = cspace[0] == 'K' ? 0 : 255;
                    else if (!strcmp(pattern, "black"))
                        line[x * numcolors + c] = cspace[0] == 'K' ? 255 : 0;
                    else
                        line[x * numcolors + c] =
                            (unsigned char)(width > 1 ? x * 255 / (width - 1) : 128);
                }
            }
        } else {
            memset(line, 0, linebytes);
            for (x = 0; x < width; x++) {
                int is_set;

                if (!strcmp(pattern, "white"))
                    is_set = cspace[0] != 'K';
                else if (!strcmp(pattern, "black"))
                    is_set = cspace[0] == 'K';
                else
                    is_set = width > 1 ? x >= width / 2 : 1;

                if (is_set)
                    line[x / 8] |= (unsigned char)(0x80 >> (x & 7));
            }
        }

        if (!cupsRasterWritePixels(ras, line, (unsigned)linebytes)) {
            fputs("make-raster: unable to write pixels\n", stderr);
            free(line);
            cupsRasterClose(ras);
            close(fd);
            return (1);
        }
    }

    free(line);
    cupsRasterClose(ras);
    close(fd);

    return (0);
}
