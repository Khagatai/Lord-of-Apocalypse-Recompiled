/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "controller_notice_ui.h"
#include "nk_ui_theme.h"

/* Clay measures words separately; shaping the completed line can be slightly
 * wider. Match the software menu's ancestor scissor on the right, so trailing
 * letters survive while scrolling/container clipping remains enforced. */
int loa_menu_text_clips(NkUiDrawCmd *commands,unsigned count,int width) {
    int right[NK_UI_DRAW_CLIP_DEPTH+1];unsigned depth=0;right[0]=width;
    for(unsigned i=0;i<count;i++) {
        NkUiDrawCmd *c=&commands[i];
        if(c->kind==NK_UI_DRAW_SCISSOR_START) {
            if(depth==NK_UI_DRAW_CLIP_DEPTH)return 0;
            int edge=c->clip[2]<right[depth]?c->clip[2]:right[depth];right[++depth]=edge;
        } else if(c->kind==NK_UI_DRAW_SCISSOR_END) {
            if(!depth)return 0;
            depth--;
        } else if(c->kind==NK_UI_DRAW_TEXT) c->clip[2]=right[depth];
    }
    return depth==0;
}

/* A small card at the window's bottom right. No scrim, focus or input claim. */
void loa_controller_notice_layout(NkUi *ui, const AceUiFrame *f) {
    if (!ui || !f || !f->notice || !f->notice[0]) return;
    NkUiViewport vp;
    loa_notice_ui_viewport(f, &vp);
    NkUiScale scale = nk_ui_scale_for_viewport(&vp);
    NkUiLayout root = {0};
    root.direction = NK_UI_LAYOUT_COLUMN;
    root.width = (NkUiSizing){NK_UI_SIZE_FIXED, scale.logical_w, 0, 0};
    root.height = (NkUiSizing){NK_UI_SIZE_FIXED, scale.logical_h, 0, 0};
    root.padding_left = root.padding_right = root.padding_top = root.padding_bottom = 16;
    root.align_x = root.align_y = NK_UI_ALIGN_END;
    if (!nk_ui_begin_container(ui, ACE_UI_ID_ROOT, &root, NULL)) return;
    float width = scale.logical_w - 32;
    if (width > 380) width = 380;
    NkUiLayout card = {0};
    card.direction = NK_UI_LAYOUT_COLUMN;
    card.width = (NkUiSizing){NK_UI_SIZE_FIXED, width, 0, 0};
    card.height.kind = NK_UI_SIZE_FIT;
    card.padding_left = card.padding_right = 16;
    card.padding_top = card.padding_bottom = 12;
    card.gap = 6;
    NkUiStyle style = {0};
    style.fill_rgba = 0x151D28F5;
    style.border_rgba = 0x877446FF;
    style.border_width = 1;
    style.corner_radius = 6;
    if (nk_ui_begin_container(ui, ACE_UI_ID_NOTICE, &card, &style)) {
        NkUiTextStyle head = nk_ui_type(NK_UI_TYPE_LABEL_S, 0xE6C781FF);
        NkUiTextStyle body = nk_ui_type(NK_UI_TYPE_BODY_S, 0xEDF1F5FF);
        head.wrap = body.wrap = true;
        nk_ui_text(ui, ACE_UI_ID_NOTICE_HEAD, f->notice_head, &head);
        nk_ui_text(ui, ACE_UI_ID_NOTICE_TEXT, f->notice, &body);
        nk_ui_end_container(ui);
    }
    nk_ui_end_container(ui);
}
