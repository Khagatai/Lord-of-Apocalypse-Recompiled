/* Test-only synthetic textures in the production private renderer. */
#include <assert.h>
int loa_live_gpu_check(void) {
    char error[180];
    assert(s_ready);
    assert(loa_live_capabilities()&(1u<<12));
    const int changes[][2]={{1,7},{1,3},{1,0},{10,1},{11,1},{11,0},{10,0}};
    NkTexRepl *loaded_pack=s_repl;
    for(unsigned step=0;step<sizeof changes/sizeof *changes;step++) {
        Target *t=target_color_acquire(0,512,3,1);assert(t);
        DepthEnt *d=depth_acquire(0x88000u,512);assert(d);
        assert(cmd_begin());
        to_layout(s_cmd,t->img,VK_IMAGE_ASPECT_COLOR_BIT,&t->layout,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkClearColorValue colour={{1,0,0,1}};VkImageSubresourceRange range={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vkCmdClearColorImage(s_cmd,t->img,t->layout,&colour,1,&range);
        to_layout(s_cmd,d->img,VK_IMAGE_ASPECT_DEPTH_BIT,&d->layout,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkClearDepthStencilValue depth={1.0f,0};range.aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT;
        vkCmdClearDepthStencilImage(s_cmd,d->img,d->layout,&depth,1,&range);
        assert(cmd_submit_wait(SR_PERF_GE_RENDER_BATCH));
        t->gpu_valid=1;t->render_gen++;target_note_drawn(t,0,0,1,1);d->guest_dirty=1;
        assert(loa_live_apply(changes[step][0],changes[step][1],error,sizeof error));
        assert(s_repl==loaded_pack);
        assert(MEM_R32(0x04000000u)==0xff0000ffu);
        assert(MEM_R16(0x04000000u+(0x88000u^0x2040u))==0xffffu); /* PSP depth address swizzle. */
        if(changes[step][0]==1)assert(s_scale==changes[step][1]+1);
        if(changes[step][0]==10)assert(s_twin_color==changes[step][1]);
        if(changes[step][0]==11)assert(s_ssaa==(changes[step][1]?2:1));
    }
    assert(!loa_live_apply(1,99,error,sizeof error));assert(s_scale==1);
    loa_test_rebuild_failure=1;assert(!loa_live_apply(1,1,error,sizeof error));assert(s_ready&&s_scale==1);
    puts("PASS: live 1x/4x/8x, full colour and SSAA rebuilds preserve GPU colour/depth; rejected rebuild restores previous renderer");
    for(int cycle=0;cycle<3;cycle++) {
        assert(loa_live_apply(12,1,error,sizeof error));
        assert(s_xs_factor==2);
        TexEnt *e=s_tex;memset(e,0,sizeof *e);s_tex_n=1;
        e->w=e->h=16;e->xs.serial=++s_xs_serial;e->hash=123;
        TexMipKey mip={0};
        assert(tex_make(16,16,1,0,1,1,1,1,&mip,&e->img,&e->mem,&e->view,&e->smp));
        e->set=make_descriptor(e->view,e->smp,s_dpool_tex);assert(e->set);
        uint32_t pixels[256];for(int i=0;i<256;i++)pixels[i]=i%2?0xff0000ff:0xffffffff;
        assert(nk_tex_scale_submit(e->xs.serial,e->hash,pixels,16,16,2,1,1));e->xs.state=XS_QUEUED;
        assert(loa_live_apply(9,1,error,sizeof error));
        assert(s_hm&&s_hm_out&&s_tex_n==0);
        nk_tex_scale_wait_idle();tex_xs_collect();assert(s_tex_n==0);
        assert(!nk_tex_scale_budget_used());
        if(loa_live_capabilities()&(1u<<8)) {
            assert(loa_live_apply(8,1,error,sizeof error));assert(s_ace_af==2);
            assert(loa_live_apply(8,0,error,sizeof error));assert(!s_ace_af);
        }
        assert(loa_live_apply(9,0,error,sizeof error));assert(!s_hm&&!s_hm_out);
        assert(loa_live_apply(12,0,error,sizeof error));assert(!s_xs_factor);
    }
    assert(!loa_live_apply(12,99,error,sizeof error));assert(!s_xs_factor);
    if(!s_repl)assert(!loa_live_apply(13,1,error,sizeof error));
    else {
        for(int i=0;i<4;i++) {
            assert(loa_live_apply(13,i%2,error,sizeof error));
            assert(loa_live_pack_enabled==i%2&&s_repl&&s_tex_n==0);
        }
        puts("PASS: loaded synthetic pack switches off/on without rereading or bypassing the pack reader");
    }
    puts("PASS: real Vulkan live texture changes, repeated on/off, late worker rejection, mip allocation/free and descriptor cleanup");
    return 1;
}
