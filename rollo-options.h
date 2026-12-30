// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo X1038 printer options.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#ifndef ROLLO_OPTIONS_H
#define ROLLO_OPTIONS_H
#include <stdbool.h>

//
// Constants...
//

#define ROLLO_DEFAULT_DARKNESS 8
#define ROLLO_DEFAULT_PRINT_RATE 6

//
// Types...
//

typedef enum rollo_media_tracking_e // Media tracking mode
{
    ROLLO_MEDIA_TRACKING_GAP,        // Gap between labels (default)
    ROLLO_MEDIA_TRACKING_CONTINUOUS, // Continuous media
    ROLLO_MEDIA_TRACKING_BLINE       // Black line marks
} rollo_media_tracking_t;

typedef enum rollo_quality_e // Print quality
{
    ROLLO_QUALITY_DRAFT,  // Threshold dither
    ROLLO_QUALITY_NORMAL, // Clustered-dot dither
    ROLLO_QUALITY_HIGH    // Blue-noise dither
} rollo_quality_t;

typedef struct rollo_options_s // Printer options
{
    int darkness;                          // Print darkness (0-15)
    int print_rate;                        // Print speed (1-8 inches/sec)
    int adjust_h_mm;                       // Horizontal adjustment in mm
    int adjust_v_mm;                       // Vertical adjustment in mm
    int rotate;                            // Rotation (0-3)
    rollo_media_tracking_t media_tracking; // Media tracking mode
    int feed_offset_mm;                    // Feed offset in mm
    bool auto_dotted;                      // Dotted line mode
    rollo_quality_t quality;               // Print quality
} rollo_options_t;

//
// Functions...
//

extern void rollo_options_init(rollo_options_t* options);
extern bool rollo_options_set(rollo_options_t* options, const char* name, const char* value);

#endif // !ROLLO_OPTIONS_H
