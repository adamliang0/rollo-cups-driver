// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo X1038 printer command output.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#ifndef ROLLO_OUTPUT_H
#define ROLLO_OUTPUT_H
#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

#include "rollo-dither.h"
#include "rollo-options.h"

//
// Types...
//

typedef ssize_t (*rollo_write_cb_t)(void* context, // I - User data
                                   const void* buffer, // I - Data to write
                                   size_t bytes); // I - Number of bytes

typedef struct rollo_sink_s // Output sink
{
    void* context;         // User data passed to the callback
    rollo_write_cb_t write; // Write callback
} rollo_sink_t;

//
// Functions...
//

extern bool rollo_output_page(const rollo_dither_t* dither, const rollo_options_t* options,
                              rollo_sink_t* sink);

#endif // !ROLLO_OUTPUT_H
