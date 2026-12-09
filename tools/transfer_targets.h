/* SPDX-License-Identifier: GPL-3.0-or-later
 * Keep isolated GE copy destinations on the GPU. Any alias keeps the original
 * CPU path; never infer a colour format for storage shared with another surface. */
#ifndef LOA_TRANSFER_TARGETS_H
#define LOA_TRANSFER_TARGETS_H
static int loa_cold_copy_enabled(void) {
    static int enabled=-1;
    if(enabled<0) {
        const char *v=getenv("LOA_GPU_COLD_COPY");
        enabled=1; /* LOA_GPU_COLD_COPY=0 retains the original transfer path. */
        if(v && *v) {
            if(!strcmp(v,"1"))enabled=1;
            else if(!strcmp(v,"0"))enabled=0;
            else {fprintf(stderr,"LOA_GPU_COLD_COPY: expected 0 or 1\n");exit(EXIT_FAILURE);}
        }
    }
    return enabled;
}
static Target *loa_transfer_target(Target *src,uint32_t src_stride,uint32_t dst_base,uint32_t dst_stride,uint32_t bpp) {
    if(!loa_cold_copy_enabled() || !src || !src->gpu_valid ||
       (src->fmt==3u?4u:2u)!=bpp || src->stride!=src_stride ||
       !dst_stride || dst_stride>FB_W)return NULL;
    const uint32_t base=vram_off(dst_base);
    const uint64_t end=(uint64_t)base+(uint64_t)dst_stride*FB_H*bpp;
    const uint32_t dx=s_ge->xf_dpos&0x3ffu,dy=(s_ge->xf_dpos>>10)&0x3ffu;
    const uint32_t width=(s_ge->xf_size&0x3ffu)+1u,height=((s_ge->xf_size>>10)&0x3ffu)+1u;
    if(end>GEGPU_VRAM_BYTES || dx+width>dst_stride || dy+height>FB_H)return NULL;
    for(int i=0;i<MAX_TGT;i++) {
        const Target *t=&s_tgts[i];
        const uint64_t t_end=(uint64_t)t->fba+(uint64_t)t->stride*FB_H*(t->fmt==3u?4u:2u);
        if(t->used && base<t_end && t->fba<end)return NULL;
    }
    for(int i=0;i<MAX_DEP;i++)
        if(s_deps[i].used && depth_span_overlaps(&s_deps[i],dst_base,(uint32_t)(end-base)))return NULL;
    /* Acquiring a slot may evict an old target. Keep the copy source recent. */
    src->lru=s_lru++;
    return target_color_acquire(base,dst_stride,src->fmt,1);
}
#endif
