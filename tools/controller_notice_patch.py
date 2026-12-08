"""Reuse the pinned Vulkan UI renderer for a title-owned nonmodal controller card."""
import hashlib
from pathlib import Path

PINNED_UI_SHA256 = 'f0d1924a55e92c7a6202f14335a7617f49a0645ff76aa603a2c076fc8273237b'
EXPORTS = ('create', 'destroy', 'frame_wants', 'record', 'viewport', 'layout')

def render(source):
    if hashlib.sha256(source).hexdigest() != PINNED_UI_SHA256:
        raise ValueError('Pinned controller-notice UI source hash mismatch')
    text = source.decode('utf-8')
    anchor = '    ace_ui_layout(ui->ui, &frame);'
    if text.count(anchor) != 1:
        raise ValueError('Controller-notice layout anchor changed')
    text = text.replace(anchor, '    loa_controller_notice_layout(ui->ui, &frame);')
    text = text.replace('#include "ace_ui.h"', '#include "ace_ui.h"\nextern void loa_controller_notice_layout(NkUi *, const AceUiFrame *);', 1)
    # Reuse the reviewed Vulkan recorder for the title menu's already-built draw
    # list. UI actions must run before recording; GPU rebuilds cannot occur here.
    start=text.index('    struct VkCommandBuffer_T *cmd =',text.index('int ace_ui_record('))
    tail=text[start:].replace('    if (!nk_ui_vk_prepare(ui->vk, list, cmd, t->frame_slot)) return 0;',
                             '    int prepared=nk_ui_vk_prepare(ui->vk,list,cmd,t->frame_slot);\n    free(commands);\n    if (!prepared) return 0;')
    text+='\nint loa_notice_ui_record_list(AceUi *ui,const AceUiTarget *t,const NkUiDrawList *list,float density) {\n'+'''
    if (!ui || !t || !t->cmd || !list || t->image_index>=t->image_count || t->frame_slot>=ui->init.frames_in_flight) return 0;
    if (!ensure_pass(ui,t->format) || !ensure_targets(ui,t)) return 0;
    extern int loa_menu_text_clips(NkUiDrawCmd *,unsigned,int);
    if (list->ncmd>SIZE_MAX/sizeof(NkUiDrawCmd)) return 0;
    NkUiDrawCmd *commands=malloc(list->ncmd*sizeof(*commands));
    if (!commands) return 0;
    memcpy(commands,list->cmd,list->ncmd*sizeof(*commands));
    if (!loa_menu_text_clips(commands,list->ncmd,t->extent.width)) { free(commands);return 0; }
    NkUiDrawList copy=*list;copy.cmd=commands;list=&copy;
    nk_ui_vk_set_scale(ui->vk,density);
'''+tail
    return ''.join(f'#define ace_ui_{name} loa_notice_ui_{name}\n' for name in EXPORTS) + text

def prepare(framework, output):
    data = render((Path(framework)/'src/rt/gpu_sdl3vk/ace_ui.c').read_bytes()).encode()
    output = Path(output); output.parent.mkdir(parents=True, exist_ok=True)
    if not output.exists() or output.read_bytes() != data:
        output.write_bytes(data)
    return dict(upstream_sha256=PINNED_UI_SHA256, generated_sha256=hashlib.sha256(data).hexdigest(),
                adapter_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                scope='nonmodal controller notice and live menu draw-list recorder; upstream unchanged')
