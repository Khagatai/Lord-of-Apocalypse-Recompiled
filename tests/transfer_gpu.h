/* Synthetic Vulkan transfers; no game data or guest program. */
int loa_transfer_gpu_check(void) {
    const uint32_t stride=512,base=0x04100000u;
    for(uint32_t fmt=0;fmt<4;fmt++) {
        coherence_reset_targets();
        uint32_t bpp=fmt==3?4:2,g0=coherence_g0(fmt),g1=coherence_g1(fmt);
        coherence_fill_raw(SR_HOST_LINEAR(0x04000000u),stride*FB_H,bpp,g0);
        coherence_fill_raw(SR_HOST_LINEAR(base),stride*FB_H,bpp,g0);
        Target *src=target_color_acquire(0,stride,fmt,1);if(!src)return 0;
        if(!cmd_begin())return 0;
        to_layout(s_cmd,src->img,VK_IMAGE_ASPECT_COLOR_BIT,&src->layout,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        uint32_t rgba=fb_unpack(g1,fmt);
        VkClearColorValue c={.float32={(rgba&255)/255.f,((rgba>>8)&255)/255.f,((rgba>>16)&255)/255.f,(rgba>>24)/255.f}};
        VkImageSubresourceRange range={.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT,.levelCount=1,.layerCount=1};
        vkCmdClearColorImage(s_cmd,src->img,src->layout,&c,1,&range);
        if(s_twin && src->timg) {
            to_layout(s_cmd,src->timg,VK_IMAGE_ASPECT_COLOR_BIT,&src->tlayout,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdClearColorImage(s_cmd,src->timg,src->tlayout,&c,1,&range);
        }
        if(!cmd_submit_wait(SR_PERF_GE_TRANSFER_BLIT))return 0;
        src->render_gen++;src->cseq=++s_write_seq;coherence_image_newer(src);
        src->wgen++;if(s_twin)src->tgen=src->wgen;
        s_ge->xf_src=0;s_ge->xf_srcw=0x040000u|stride;s_ge->xf_dst=0x100000;s_ge->xf_dstw=0x040000u|stride;
        s_ge->xf_spos=3u|(5u<<10);s_ge->xf_dpos=7u|(11u<<10);s_ge->xf_size=39u|(16u<<10);
        unsigned long reads=s_cnt_readback;
        if(!hook_xfer(fmt==3?1:0))return 0;
        Target *dst=target_find_by_fba(0x100000);if(!dst || s_cnt_readback!=reads)return 0;
        uint64_t waits=0;for(int n=0;n<GEGPU_BOUNDARY_COUNT;n++)waits+=s_replay_stats.boundary[n].waits;
        if(!hook_xfer(fmt==3?1:0))return 0;
        uint64_t after=0;for(int n=0;n<GEGPU_BOUNDARY_COUNT;n++)after+=s_replay_stats.boundary[n].waits;
        if(s_async_submit && after!=waits){fprintf(stderr,"warm transfer stalled the CPU\n");return 0;}
        if(s_twin && (!dst->timg || dst->tgen!=dst->wgen))return 0;
        if(!target_readback(dst))return 0;
        for(uint32_t y=0;y<FB_H;y++)for(uint32_t x=0;x<stride;x++) {
            uint32_t value=0;memcpy(&value,SR_HOST_LINEAR(base+(y*stride+x)*bpp),bpp);
            uint32_t want=x>=7&&x<47&&y>=11&&y<28?g1:g0;
            if(value!=want){fprintf(stderr,"cold transfer mismatch fmt=%u x=%u y=%u\n",fmt,x,y);return 0;}
        }
        /* An already allocated colour range, any depth alias and a wrapped row
         * must not become a new inferred transfer target. */
        if(loa_transfer_target(src,stride,base,stride,bpp))return 0;
        DepthEnt old=s_deps[0];memset(&s_deps[0],0,sizeof s_deps[0]);
        s_deps[0].used=1;s_deps[0].zba=0x140000;s_deps[0].zstride=stride;
        Target *alias=loa_transfer_target(src,stride,0x04140000u,stride,bpp);s_deps[0]=old;
        if(alias || loa_transfer_target(src,stride,0x04140000u,32,bpp))return 0;
        coherence_reset_targets();
    }
    puts("PASS: cold GPU transfers preserve four PSP formats, partial rectangles and untouched pixels; colour/depth aliases and wrapped rows refused");return 1;
}
