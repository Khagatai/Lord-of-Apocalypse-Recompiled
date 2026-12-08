"""Identity-checked private menu renderer; the framework checkout stays pinned."""
import hashlib
from pathlib import Path
PINNED_SHA256='e7fd9b6f2b35f8a8070693d86cec67de82c1070acda623fe4b0157382622c3a0'
def render(source):
    if hashlib.sha256(source).hexdigest()!=PINNED_SHA256:raise ValueError('Pinned menu software renderer hash mismatch')
    text=source.decode()
    old='    NkUiSdlrStats stats;'
    if text.count(old)!=1:raise ValueError('Menu renderer state anchor changed')
    text=text.replace(old,'    int loa_error;\n'+old)
    old='    ++r->render_count;'
    if text.count(old)!=1:raise ValueError('Menu render counter anchor changed')
    text=text.replace(old,'    r->loa_error = 0;\n'+old)
    old='    return ok;\n}\n\n#endif /* NK_UI_WITH_SDL */'
    if text.count(old)!=1:raise ValueError('Menu render result anchor changed')
    text=text.replace(old,'    return ok && !r->loa_error;\n}\n\n#endif /* NK_UI_WITH_SDL */')
    old='static void nk_ui_sdlr_flush_quads(NkUiSdlr *r, int page, int quads) {'
    if text.count(old)!=1:raise ValueError('Menu glyph anchor changed')
    text=text.replace(old,'#include "ui_software_fast.h"\n\n'+old)
    old='    SDL_RenderGeometryRaw(r->renderer, r->pages[page].texture,'
    if text.count(old)!=1:raise ValueError('Menu glyph draw anchor changed')
    text=text.replace(old,'    if (loa_ui_glyphs(r, page, quads)) return;\n'+old)
    old='    SDL_RenderGeometryRaw(r->renderer, NULL,\n'
    if text.count(old)!=1:raise ValueError('Menu geometry draw anchor changed')
    text=text.replace(old,'    if (loa_ui_triangles(r, list, first, count)) return;\n'+old)
    old='''        if (geometry && !clip.empty) {
            /* Commands append their indices in order, so neighbours batch. */'''
    if text.count(old)!=1:raise ValueError('Menu fill anchor changed')
    text=text.replace(old,'''        if (geometry && !clip.empty) {
            if (loa_ui_fast(r)) {
                NkUiPixelRect visible = nk_ui_sdlr_clip_current(&clip);
                if ((int64_t)cmd->bounds[2]+1 < visible.x0 || (int64_t)cmd->bounds[0]-1 > visible.x1 ||
                    (int64_t)cmd->bounds[3]+1 < visible.y0 || (int64_t)cmd->bounds[1]-1 > visible.y1) continue;
            }
            if (loa_ui_fast(r) && cmd->kind == NK_UI_DRAW_RECTANGLE && (cmd->rgba_pm & 255u) == 255u &&
                cmd->bounds[2] - cmd->bounds[0] >= 64 && cmd->bounds[3] - cmd->bounds[1] >= 24) {
                nk_ui_sdlr_draw_triangles(r, list, batch_first, batch_count);
                batch_count = 0;
                if (loa_ui_fill(r, list, cmd)) continue;
            }
            /* Commands append their indices in order, so neighbours batch. */''')
    return text
def prepare(framework,output):
    data=render((Path(framework)/'src/ui/backend/nk_ui_sdlr.c').read_bytes()).encode()
    output=Path(output);output.parent.mkdir(parents=True,exist_ok=True)
    if not output.exists() or output.read_bytes()!=data:output.write_bytes(data)
    return dict(upstream_sha256=PINNED_SHA256,generated_sha256=hashlib.sha256(data).hexdigest(),scope='software UI span fills and glyph copies; original triangles retained for AA edges and unsupported geometry')
