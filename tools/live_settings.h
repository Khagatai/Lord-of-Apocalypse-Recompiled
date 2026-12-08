/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LOA_LIVE_SETTINGS_H
#define LOA_LIVE_SETTINGS_H
#include <stddef.h>
unsigned loa_live_capabilities(void);
int loa_live_apply(int index,int code,char *error,size_t capacity);
int loa_live_present(int index,int code,char *error,size_t capacity) __attribute__((weak));
int loa_live_texture(int index,int code,char *error,size_t capacity);
int loa_live_fsr(int enabled,char *error,size_t capacity) __attribute__((weak));
#endif
