// SPDX-License-Identifier: GPL-3.0-only
//
// Verify Rollo option defaults and PPD-style value parsing.
//

#include <stdio.h>
#include <string.h>

#include "../rollo-options.h"

static int failures = 0;

#define CHECK(condition)                                                         \
    do {                                                                         \
        if (!(condition)) {                                                      \
            fprintf(stderr, "check-options: %s failed at line %d\n", #condition, \
                    __LINE__);                                                   \
            failures++;                                                          \
        }                                                                        \
    } while (0)

int main(void)
{
    rollo_options_t options;

    rollo_options_init(&options);

    CHECK(options.darkness == ROLLO_DEFAULT_DARKNESS);
    CHECK(options.print_rate == ROLLO_DEFAULT_PRINT_RATE);
    CHECK(options.adjust_h_mm == 0);
    CHECK(options.adjust_v_mm == 0);
    CHECK(options.rotate == 0);
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_GAP);
    CHECK(options.feed_offset_mm == 0);
    CHECK(!options.auto_dotted);
    CHECK(options.quality == ROLLO_QUALITY_NORMAL);

    CHECK(rollo_options_set(&options, "cupsPrintQuality", "Draft"));
    CHECK(options.quality == ROLLO_QUALITY_DRAFT);
    CHECK(rollo_options_set(&options, "cupsPrintQuality", "High"));
    CHECK(options.quality == ROLLO_QUALITY_HIGH);
    CHECK(rollo_options_set(&options, "cupsPrintQuality", "Normal"));
    CHECK(options.quality == ROLLO_QUALITY_NORMAL);

    CHECK(rollo_options_set(&options, "roMediaTracking", "Continuous"));
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_CONTINUOUS);
    CHECK(rollo_options_set(&options, "roMediaTracking", "BLine"));
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_BLINE);
    CHECK(rollo_options_set(&options, "roMediaTracking", "Gap"));
    CHECK(options.media_tracking == ROLLO_MEDIA_TRACKING_GAP);

    CHECK(rollo_options_set(&options, "roDarkness", "12"));
    CHECK(options.darkness == 12);
    CHECK(rollo_options_set(&options, "roDarkness", "Default"));
    CHECK(options.darkness == 12);
    CHECK(!rollo_options_set(&options, "roDarkness", "16"));
    CHECK(options.darkness == 12);
    CHECK(!rollo_options_set(&options, "roDarkness", "12x"));
    CHECK(!rollo_options_set(&options, "roDarkness", ""));

    CHECK(rollo_options_set(&options, "roPrintRate", "4"));
    CHECK(options.print_rate == 4);
    CHECK(!rollo_options_set(&options, "roPrintRate", "0"));
    CHECK(!rollo_options_set(&options, "roPrintRate", "9"));

    CHECK(rollo_options_set(&options, "roAdjustHorizontal", "-20"));
    CHECK(options.adjust_h_mm == -20);
    CHECK(rollo_options_set(&options, "roAdjustVertical", "20"));
    CHECK(options.adjust_v_mm == 20);
    CHECK(!rollo_options_set(&options, "roAdjustHorizontal", "21"));

    CHECK(rollo_options_set(&options, "roRotate", "3"));
    CHECK(options.rotate == 3);
    CHECK(!rollo_options_set(&options, "roRotate", "4"));

    CHECK(rollo_options_set(&options, "roFeedOffset", "-5"));
    CHECK(options.feed_offset_mm == -5);
    CHECK(rollo_options_set(&options, "roAutoDotted", "True"));
    CHECK(options.auto_dotted);
    CHECK(rollo_options_set(&options, "roAutoDotted", "False"));
    CHECK(!options.auto_dotted);

    CHECK(!rollo_options_set(&options, "unknownOption", "1"));
    CHECK(!rollo_options_set(NULL, "roDarkness", "1"));
    CHECK(!rollo_options_set(&options, NULL, "1"));
    CHECK(!rollo_options_set(&options, "roDarkness", NULL));

    if (failures)
        return (1);

    puts("check-options: all checks passed");
    return (0);
}
