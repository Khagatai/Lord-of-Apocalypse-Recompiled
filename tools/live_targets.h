/* SPDX-License-Identifier: GPL-3.0-or-later
 * GE reconfiguration on the guest/GUI thread while F1 owns the input. Commit
 * colour and depth before releasing resources; the guest and mounted ISO stay
 * alive. A failed allocation is cleaned up and the previous renderer is rebuilt. */
#ifdef LOA_LIVE_REBUILD_TEST
static int loa_test_rebuild_failure;
#endif
static void loa_live_zero_released_handles(void) {
    s_pool=VK_NULL_HANDLE;s_rp=VK_NULL_HANDLE;s_xfer=VK_NULL_HANDLE;s_xfer_m=VK_NULL_HANDLE;s_xfer_map=NULL;
    s_dlayout=VK_NULL_HANDLE;s_dpool_tex=s_dpool_fix=VK_NULL_HANDLE;s_playout=VK_NULL_HANDLE;
    s_vs=s_fs=VK_NULL_HANDLE;s_white=VK_NULL_HANDLE;s_white_mem=VK_NULL_HANDLE;
    s_white_view=VK_NULL_HANDLE;s_white_smp=VK_NULL_HANDLE;s_white_set=VK_NULL_HANDLE;
    s_snapimg=VK_NULL_HANDLE;s_snapimg_mem=VK_NULL_HANDLE;s_snap_view=VK_NULL_HANDLE;
    memset(s_smp,0,sizeof s_smp);memset(s_snap_set,0,sizeof s_snap_set);
    s_snap_layout=VK_IMAGE_LAYOUT_UNDEFINED;s_tmpl_ok=0;s_nbatch=s_nverts=s_nwbatch=0;
    s_tex_cur=NULL;s_tex_plain_set=VK_NULL_HANDLE;s_submit_cursor=0;s_hm_scratch=NULL;s_tri_state.valid=0;
}
static int loa_live_rebuild_targets(int index,int code,char *error,size_t capacity) {
    if(!s_ready||(index!=1&&index!=10&&index!=11))return 0;
    if((index==1&&(code<0||code>7))||(index!=1&&(code<0||code>1)))return 0;
    int old_scale=s_scale,old_colour=s_twin_color,old_ssaa=s_ssaa;
    int next_scale=index==1?code+1:old_scale,next_colour=index==10?code:old_colour,next_ssaa=index==11?(code?2:1):old_ssaa;
    VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(s_pdev,&props);
    uint32_t side=(uint32_t)(FB_W*next_scale*next_ssaa);
    if(side>props.limits.maxImageDimension2D||side>props.limits.maxFramebufferWidth||side>props.limits.maxViewportDimensions[0]) {
        snprintf(error,capacity,"The requested resolution exceeds this GPU's image/framebuffer limits.");return 0;
    }
    if(!submit_pending()||!cmd_drain(GEGPU_BOUNDARY_LIFETIME)) {
        snprintf(error,capacity,"Pending GPU work could not finish; graphics are unchanged.");return 0;
    }
    for(int i=0;i<READBACK_FRAMES;i++)if(readback_finish(s_readback+i,1,1)<0)return 0;
    for(int i=0;i<MAX_TGT;i++)if(s_tgts[i].used&&s_tgts[i].gpu_valid&&!target_readback(s_tgts+i)) {
        snprintf(error,capacity,"Could not preserve a colour target; graphics are unchanged.");return 0;
    }
    for(int i=0;i<MAX_DEP;i++)if(s_deps[i].used&&!depth_readback_to_guest(s_deps+i)) {
        snprintf(error,capacity,"Could not preserve a depth target; graphics are unchanged.");return 0;
    }
    int af=s_ace_af,mips=s_hm,xbrz=s_xs_factor,pack=loa_live_pack_enabled;
    /* Retain the already verified pack reader/index; resolution changes must
     * not rescan or regenerate thousands of local texture files. */
    loa_live_held_pack=s_repl;s_repl=NULL;
    gegpu_shutdown();loa_live_zero_released_handles();
    loa_live_scale=next_scale;loa_live_colour=next_colour;loa_live_ssaa=next_ssaa;
    int ok=gegpu_init();
#ifdef LOA_LIVE_REBUILD_TEST
    if(loa_test_rebuild_failure){loa_test_rebuild_failure=0;ok=0;}
#endif
    if(ok&&(s_scale!=next_scale||s_ssaa!=next_ssaa||(next_colour&&!s_twin_color)))ok=0;
    if(ok&&s_ge->fbw&&!(s_ge->fbw&~2047u)&&s_ge->fbfmt<=3&&!target_acquire())ok=0;
    if(!ok) {
        /* Init owns zero-initialised handles even if it failed before s_ready. */
        if(s_repl){loa_live_held_pack=s_repl;s_repl=NULL;}
        s_ready=1;gegpu_shutdown();loa_live_zero_released_handles();
        loa_live_scale=old_scale;loa_live_colour=old_colour;loa_live_ssaa=old_ssaa;
        if(!gegpu_init()) {
            fprintf(stderr,"LOA_LIVE: fatal: graphics allocation and previous-state recovery both failed\n");exit(1);
        }
        snprintf(error,capacity,"The GPU rejected that configuration; previous graphics restored.");
    }
    char restore[180];
    if(!loa_live_texture(8,af?af==2?1:af==4?2:af==8?3:4:0,restore,sizeof restore)||
       !loa_live_texture(9,mips,restore,sizeof restore)||
       !loa_live_texture(12,xbrz?xbrz-1:0,restore,sizeof restore)) {
        snprintf(error,capacity,"Renderer rebuilt, but a texture option could not be restored: %.95s",restore);return 0;
    }
    loa_live_pack_enabled=pack;
    fprintf(stderr,"LOA_LIVE: targets scale=%d colour=%d ssaa=%d success=%d; guest continues\n",s_scale,s_twin_color,s_ssaa,ok);
    return ok;
}
