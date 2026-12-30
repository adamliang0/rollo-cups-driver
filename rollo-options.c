// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo X1038 printer options.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#include "rollo-options.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

//
// Local functions...
//

static bool parse_int(const char* value, int minimum, int maximum, int* result);

//
// 'rollo_options_init()' - Set the default printer options.
//

void rollo_options_init(rollo_options_t* options) // I - Options
{
    if (!options)
        return;

    memset(options, 0, sizeof(rollo_options_t));

    options->darkness = ROLLO_DEFAULT_DARKNESS;
    options->print_rate = ROLLO_DEFAULT_PRINT_RATE;
    options->adjust_h_mm = 0;
    options->adjust_v_mm = 0;
    options->rotate = 0;
    options->media_tracking = ROLLO_MEDIA_TRACKING_GAP;
    options->feed_offset_mm = 0;
    options->auto_dotted = false;
    options->quality = ROLLO_QUALITY_NORMAL;
}

//
// 'rollo_options_set()' - Set a printer option from a PPD-style name and value.
//

bool rollo_options_set(rollo_options_t* options, // I - Options
                       const char* name,        // I - Option name
                       const char* value)       // I - Option value
{
    int parsed;

    if (!options || !name || !value)
        return (false);

    if (!strcasecmp(name, "cupsPrintQuality")) {
        if (!strcasecmp(value, "Normal"))
            options->quality = ROLLO_QUALITY_NORMAL;
        else if (!strcasecmp(value, "High"))
            options->quality = ROLLO_QUALITY_HIGH;
        else
            options->quality = ROLLO_QUALITY_DRAFT;

        return (true);
    } else if (!strcasecmp(name, "roMediaTracking")) {
        if (!strcasecmp(value, "Continuous"))
            options->media_tracking = ROLLO_MEDIA_TRACKING_CONTINUOUS;
        else if (!strcasecmp(value, "BLine"))
            options->media_tracking = ROLLO_MEDIA_TRACKING_BLINE;
        else
            options->media_tracking = ROLLO_MEDIA_TRACKING_GAP;

        return (true);
    } else if (!strcasecmp(name, "roDarkness")) {
        if (strcasecmp(value, "Default")) {
            if (!parse_int(value, 0, 15, &parsed))
                return (false);
            options->darkness = parsed;
        }

        return (true);
    } else if (!strcasecmp(name, "roPrintRate")) {
        if (strcasecmp(value, "Default")) {
            if (!parse_int(value, 1, 8, &parsed))
                return (false);
            options->print_rate = parsed;
        }

        return (true);
    } else if (!strcasecmp(name, "roAdjustHorizontal")) {
        if (!parse_int(value, -20, 20, &parsed))
            return (false);
        options->adjust_h_mm = parsed;
        return (true);
    } else if (!strcasecmp(name, "roAdjustVertical")) {
        if (!parse_int(value, -20, 20, &parsed))
            return (false);
        options->adjust_v_mm = parsed;
        return (true);
    } else if (!strcasecmp(name, "roRotate")) {
        if (!parse_int(value, 0, 3, &parsed))
            return (false);
        options->rotate = parsed;
        return (true);
    } else if (!strcasecmp(name, "roAutoDotted")) {
        options->auto_dotted = !strcasecmp(value, "True");
        return (true);
    } else if (!strcasecmp(name, "roFeedOffset")) {
        if (!parse_int(value, -20, 20, &parsed))
            return (false);
        options->feed_offset_mm = parsed;
        return (true);
    }

    return (false);
}

//
// 'parse_int()' - Parse an integer within a closed range.
//

static bool parse_int(const char* value, // I - String to parse
                      int minimum,       // I - Minimum value
                      int maximum,       // I - Maximum value
                      int* result)       // O - Parsed value
{
    char* end;
    long parsed;

    if (!value || !*value)
        return (false);

    errno = 0;
    parsed = strtol(value, &end, 10);

    if (errno || end == value || *end || parsed < minimum || parsed > maximum)
        return (false);

    if (parsed < INT_MIN || parsed > INT_MAX)
        return (false);

    *result = (int)parsed;

    return (true);
}
