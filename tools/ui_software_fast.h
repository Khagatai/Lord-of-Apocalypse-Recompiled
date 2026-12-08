/* SPDX-License-Identifier: GPL-3.0-or-later
 * Fast software-renderer primitives; retain original geometry for curved edges.
 * Included only by the identity-checked private nk_ui_sdlr copy. */
static int loa_ui_fast(NkUiSdlr *r) {
    const char *off=getenv("LOA_UI_FAST_RENDER");
    const char *name=SDL_GetRendererName(r->renderer);
    return (!off||strcmp(off,"0"))&&name&&!strcmp(name,"software");
}
static int loa_ui_inside(const NkUiVertex *outline,unsigned n,float x,float y) {
    int positive=0,negative=0;
    for(unsigned i=0;i<n;i++) {
        const NkUiVertex *a=outline+i,*b=outline+(i+1)%n;
        float cross=(b->x-a->x)*(y-a->y)-(b->y-a->y)*(x-a->x);
        positive|=cross>.0001f;negative|=cross<-.0001f;
        if(positive&&negative)return 0;
    }
    return positive||negative;
}
/* SDL converts the complete vertex array supplied to GeometryRaw, even when
 * indices use only one tiny widget. Submit the referenced span, not the page. */
static int loa_ui_triangles(NkUiSdlr *r,const NkUiDrawList *list,uint32_t first,uint32_t count) {
    if(!loa_ui_fast(r)||!count||count>8192)return 0;
    uint32_t low=UINT32_MAX,high=0,indices[8192];
    for(uint32_t i=0;i<count;i++){uint32_t v=list->idx[first+i];if(v<low)low=v;if(v>high)high=v;}
    for(uint32_t i=0;i<count;i++)indices[i]=list->idx[first+i]-low;
    const NkUiVertex *v=list->v+low;
    if(!SDL_RenderGeometryRaw(r->renderer,NULL,&v->x,sizeof(NkUiVertex),r->colors+low,sizeof(SDL_FColor),
        &v->u,sizeof(NkUiVertex),(int)(high-low+1),indices,(int)count,sizeof(uint32_t)))r->loa_error=1;
    return 1;
}
/* Fill a proven opaque interior using SDL's span fill, then render the original
 * antialiased triangles only in the four disjoint edge strips. */
static int loa_ui_fill(NkUiSdlr *r,const NkUiDrawList *list,const NkUiDrawCmd *cmd) {
    if(cmd->kind!=NK_UI_DRAW_RECTANGLE||(cmd->rgba_pm&255)!=255||!loa_ui_fast(r))return 0;
    int w=cmd->bounds[2]-cmd->bounds[0],h=cmd->bounds[3]-cmd->bounds[1];
    if(w<64||h<24||(int64_t)w*h<4096)return 0;
    uint32_t base=list->idx[cmd->first],n=0;
    /* Recognise the pinned core's opaque inner fan plus its transparent AA ring. */
    while(3*(n+1)<=cmd->count&&list->idx[cmd->first+3*n]==base)n++;
    if(n<4||n>128||cmd->count!=n*9||base+2*n>=list->nv)return 0;
    for(unsigned i=0;i<n;i++) {
        if(list->idx[cmd->first+3*i+1]!=base+1+i||list->idx[cmd->first+3*i+2]!=base+1+(i+1)%n||
           list->v[base+1+i].rgba_pm!=cmd->rgba_pm||list->v[base+1+n+i].rgba_pm!=0)return 0;
    }
    if(list->v[base].rgba_pm!=cmd->rgba_pm)return 0;
    uint32_t indices[1152];
    for(uint32_t i=0;i<cmd->count;i++) {
        uint32_t index=list->idx[cmd->first+i];if(index<base||index>base+2*n)return 0;
        indices[i]=index-base;
    }
    SDL_Rect core={0};int interior=0;
    const NkUiVertex *outline=list->v+base+1;
    for(int margin=1;margin<=32&&2*margin<w&&2*margin<h;margin++) {
        core=(SDL_Rect){cmd->bounds[0]+margin,cmd->bounds[1]+margin,w-2*margin,h-2*margin};
        if(loa_ui_inside(outline,n,(float)core.x,(float)core.y)&&
           loa_ui_inside(outline,n,(float)(core.x+core.w),(float)core.y)&&
           loa_ui_inside(outline,n,(float)core.x,(float)(core.y+core.h))&&
           loa_ui_inside(outline,n,(float)(core.x+core.w),(float)(core.y+core.h))){interior=1;break;}
    }
    if(!interior)return 0;
    int output_w,output_h;float sx,sy;SDL_Rect viewport;
    if(!SDL_GetRenderOutputSize(r->renderer,&output_w,&output_h))return 0;
    SDL_GetRenderScale(r->renderer,&sx,&sy);SDL_GetRenderViewport(r->renderer,&viewport);
    if(sx!=1||sy!=1||viewport.x||viewport.y||viewport.w!=output_w||viewport.h!=output_h)return 0;
    bool clipped=SDL_RenderClipEnabled(r->renderer);SDL_Rect clip={0,0,output_w,output_h};
    if(clipped)SDL_GetRenderClipRect(r->renderer,&clip);
    Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r->renderer,&red,&green,&blue,&alpha);
    SDL_SetRenderDrawColor(r->renderer,(cmd->rgba_pm>>24)&255,(cmd->rgba_pm>>16)&255,(cmd->rgba_pm>>8)&255,255);
    SDL_FRect fill={(float)core.x,(float)core.y,(float)core.w,(float)core.h};
    SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r->renderer,&blend);
    SDL_SetRenderDrawBlendMode(r->renderer,SDL_BLENDMODE_NONE);
    if(!SDL_RenderFillRect(r->renderer,&fill))r->loa_error=1;
    SDL_SetRenderDrawBlendMode(r->renderer,blend);
    SDL_SetRenderDrawColor(r->renderer,red,green,blue,alpha);
    SDL_Rect strips[4]={{clip.x,clip.y,clip.w,core.y-clip.y},
        {clip.x,core.y+core.h,clip.w,clip.y+clip.h-core.y-core.h},
        {clip.x,core.y,core.x-clip.x,core.h},
        {core.x+core.w,core.y,clip.x+clip.w-core.x-core.w,core.h}};
    for(int i=0;i<4;i++) {
        SDL_Rect part;
        if(strips[i].w<=0||strips[i].h<=0||!SDL_GetRectIntersection(&strips[i],&clip,&part))continue;
        SDL_SetRenderClipRect(r->renderer,&part);
        const NkUiVertex *v=list->v+base;
        if(!SDL_RenderGeometryRaw(r->renderer,NULL,&v->x,sizeof(NkUiVertex),r->colors+base,sizeof(SDL_FColor),
            &v->u,sizeof(NkUiVertex),(int)(2*n+1),indices,(int)cmd->count,sizeof(uint32_t)))r->loa_error=1;
    }
    SDL_SetRenderClipRect(r->renderer,clipped?&clip:NULL);
    return 1;
}
/* SDL's texture-copy path avoids software triangle rasterisation per glyph. */
static int loa_ui_glyphs(NkUiSdlr *r,int page,int quads) {
    if(!loa_ui_fast(r))return 0;
    SDL_Texture *texture=r->pages[page].texture;
    float old_r,old_g,old_b,old_a;
    SDL_GetTextureColorModFloat(texture,&old_r,&old_g,&old_b);SDL_GetTextureAlphaModFloat(texture,&old_a);
    for(int i=0;i<quads;i++) {
        const NkUiSdlrQuadVertex *q=r->quad_vertices+i*4;
        SDL_FRect src={q[0].u*r->page_size,q[0].v*r->page_size,(q[2].u-q[0].u)*r->page_size,(q[2].v-q[0].v)*r->page_size};
        SDL_FRect dst={q[0].x,q[0].y,q[2].x-q[0].x,q[2].y-q[0].y};
        SDL_SetTextureColorModFloat(texture,q[0].color.r,q[0].color.g,q[0].color.b);
        SDL_SetTextureAlphaModFloat(texture,q[0].color.a);
        if(!SDL_RenderTexture(r->renderer,texture,&src,&dst))r->loa_error=1;
    }
    SDL_SetTextureColorModFloat(texture,old_r,old_g,old_b);SDL_SetTextureAlphaModFloat(texture,old_a);
    return 1;
}
