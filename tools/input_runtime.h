/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LOA_INPUT_RUNTIME_H
#define LOA_INPUT_RUNTIME_H
int loa_bind_begin(int device);
int loa_bind_take(int *source);
int loa_bind_event(const void *event);
void loa_mouse_options(int enabled,int sensitivity,int inverted);
int loa_mouse_enabled(void);
int loa_mouse_wants_capture(void);
void loa_mouse_event(const void *event);
void loa_mouse_take(float *x,float *y);
void loa_mouse_reset(void);
unsigned loa_mouse_target_buttons(void);
#endif
