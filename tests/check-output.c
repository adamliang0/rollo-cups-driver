// SPDX-License-Identifier: GPL-3.0-only
//
// Verify the printer command stream produced by rastertorollo.
//
// Usage: check-output FILE WIDTH HEIGHT BYTEVALUE
//        check-output FILE WIDTH HEIGHT --equal-rows ROW1 ROW2
//
// Checks that the BITMAP dimensions match, every bitmap byte equals
// BYTEVALUE (or that rows ROW1 and ROW2 are identical with --equal-rows),
// and the stream ends with PRINT 1,1.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

int main(int argc, char* argv[]) {
    const char* path;
    unsigned expected_width, expected_height, expected_value;
    FILE* fp;
    int equal_row1 = -1, equal_row2 = -1;
    long filesize;
    unsigned char* data;
    unsigned char *bitmap, *end;
    size_t datalen;
    unsigned width, height, value, x, y;
    int n;

    if (argc == 7 && !strcmp(argv[4], "--equal-rows")) {
        equal_row1 = atoi(argv[5]);
        equal_row2 = atoi(argv[6]);
        expected_value = 0;
    } else if (argc == 5) {
        expected_value = (unsigned)strtoul(argv[4], NULL, 0);
    } else {
        fputs("Usage: check-output FILE WIDTH HEIGHT BYTEVALUE\n"
              "       check-output FILE WIDTH HEIGHT --equal-rows ROW1 ROW2\n",
              stderr);
        return (1);
    }

    path = argv[1];
    expected_width = (unsigned)strtoul(argv[2], NULL, 10);
    expected_height = (unsigned)strtoul(argv[3], NULL, 10);

    if ((fp = fopen(path, "rb")) == NULL) {
        perror("check-output: fopen");
        return (1);
    }

    if (fseek(fp, 0, SEEK_END) != 0 || (filesize = ftell(fp)) < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fputs("check-output: unable to size file\n", stderr);
        fclose(fp);
        return (1);
    }

    if ((data = malloc((size_t)filesize + 1)) == NULL) {
        fputs("check-output: out of memory\n", stderr);
        fclose(fp);
        return (1);
    }

    if (fread(data, 1, (size_t)filesize, fp) != (size_t)filesize) {
        fputs("check-output: unable to read file\n", stderr);
        free(data);
        fclose(fp);
        return (1);
    }

    fclose(fp);
    data[filesize] = '\0';

    // Find the BITMAP command line...
    bitmap = NULL;
    for (y = 0; y < (unsigned)filesize; y++) {
        if (!strncmp((char*)data + y, "BITMAP ", 7) && (y == 0 || data[y - 1] == '\n')) {
            bitmap = data + y;
            break;
        }
    }

    if (bitmap == NULL) {
        fputs("check-output: no BITMAP command found\n", stderr);
        free(data);
        return (1);
    }

    if (sscanf((char*)bitmap, "BITMAP 0,0,%u,%u,1,%n", &width, &height, &n) != 2) {
        fputs("check-output: malformed BITMAP command\n", stderr);
        free(data);
        return (1);
    }

    if (width != expected_width || height != expected_height) {
        fprintf(stderr, "check-output: expected bitmap %ux%u, got %ux%u\n", expected_width,
                expected_height, width, height);
        free(data);
        return (1);
    }

    bitmap += n;
    datalen = (size_t)width * (size_t)height;
    end = bitmap + datalen;

    if ((size_t)(end - data) + 10 > (size_t)filesize || memcmp(end, "PRINT 1,1\n", 10) != 0) {
        fputs("check-output: missing PRINT command after bitmap\n", stderr);
        free(data);
        return (1);
    }

    if (equal_row1 >= 0) {
        if ((unsigned)equal_row1 >= height || (unsigned)equal_row2 >= height) {
            fputs("check-output: row index out of range\n", stderr);
            free(data);
            return (1);
        }
        if (memcmp(bitmap + (size_t)equal_row1 * width, bitmap + (size_t)equal_row2 * width,
                   width) != 0) {
            fprintf(stderr, "check-output: row %d differs from row %d\n", equal_row1, equal_row2);
            free(data);
            return (1);
        }
    } else {
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; x++) {
                value = bitmap[(size_t)y * width + x];

                if (value != expected_value) {
                    fprintf(stderr,
                            "check-output: bitmap byte at row %u col %u is 0x%02x, "
                            "expected 0x%02x\n",
                            y, x, value, expected_value);
                    free(data);
                    return (1);
                }
            }
        }
    }

    free(data);
    return (0);
}
