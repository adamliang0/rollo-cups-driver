// SPDX-License-Identifier: GPL-3.0-only
//
// Rollo PAPPL printer application definitions.
//
// This program is free software.  Distribution and use rights are outlined in
// the file "COPYING".
//

#ifndef ROLLO_PAPPL_H
#define ROLLO_PAPPL_H

#include <pappl/pappl.h>

#include "rollo-options.h"

//
// Functions...
//

extern const char* rollo_pappl_autoadd(const char* device_info, const char* device_uri,
                                       const char* device_id, void* data);
extern bool rollo_pappl_driver_cb(pappl_system_t* system, const char* driver_name,
                                  const char* device_uri, const char* device_id,
                                  pappl_pr_driver_data_t* driver_data, ipp_t** driver_attrs,
                                  void* data);
extern bool rollo_pappl_options(const pappl_pr_options_t* pappl, rollo_options_t* options);

#endif // !ROLLO_PAPPL_H
