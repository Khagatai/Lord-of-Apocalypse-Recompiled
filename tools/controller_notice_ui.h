/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LOA_CONTROLLER_NOTICE_UI_H
#define LOA_CONTROLLER_NOTICE_UI_H
#include "ace_ui.h"
#include "nk_ui_draw.h"
AceUi *loa_notice_ui_create(const AceUiInit *, char *, size_t);
void loa_notice_ui_destroy(AceUi *);
int loa_notice_ui_record(AceUi *, const AceUiTarget *, const AceUiFrame *);
int loa_notice_ui_record_list(AceUi *, const AceUiTarget *, const NkUiDrawList *, float);
int loa_menu_text_clips(NkUiDrawCmd *,unsigned,int);
void loa_notice_ui_viewport(const AceUiFrame *, NkUiViewport *);
void loa_controller_notice_layout(NkUi *, const AceUiFrame *);
#endif
