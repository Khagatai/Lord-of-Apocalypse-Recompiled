/* SPDX-License-Identifier: GPL-3.0-or-later
 * Included in the private GE renderer. Finish GE work before freeing descriptors,
 * reject stale worker results by changing every entry's content generation. */
unsigned loa_live_capabilities(void) {
    if(!s_ready||!s_dev||!loa_live_present||!loa_live_fsr)return 0;
    unsigned mask=(1u<<1)|(1u<<2)|(1u<<3)|(1u<<4)|(1u<<5)|(1u<<6)|(1u<<7)|(1u<<9)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<14)|(1u<<15);
    char error[4];if(loa_live_present(8,0,error,sizeof error)>=2)mask|=1u<<8;
    if(s_repl)mask|=1u<<13;
    return mask;
}
int loa_live_texture(int index,int code,char *error,size_t capacity) {
    int af[]={0,2,4,8,16};
    if(!s_ready||!s_dev)return 0;
    if(index==8&&(code<0||code>4))return 0;
    if((index==9||index==13||index==15)&&(code<0||code>1))return 0;
    if(index==12&&(code<0||code>5))return 0;
    if(index!=8&&index!=9&&index!=12&&index!=13&&index!=15)return 0;
    if(index==8) {
        int limit=loa_live_present(8,0,error,capacity);
        if(af[code]>limit){snprintf(error,capacity,"This GPU supports at most %dx texture filtering.",limit);return 0;}
    }
    if(index==13&&!s_repl){snprintf(error,capacity,"Enable HD and restart once to verify/load the local pack.");return 0;}
    if(!submit_pending()||!cmd_drain(GEGPU_BOUNDARY_LIFETIME)) {
        snprintf(error,capacity,"The GPU could not finish pending texture work.");return 0;
    }
    if(index==9&&code&&!s_hm) {
        loa_live_mips_request=1;tex_hm_init();loa_live_mips_request=0;
        if(!s_hm){snprintf(error,capacity,"Not enough memory for the mipmap builder.");return 0;}
    }
    for(int i=0;i<s_tex_n;i++) {
        TexEnt *e=s_tex+i;
        if(e->set_af)vkFreeDescriptorSets(s_dev,s_dpool_tex,1,&e->set_af);
        if(e->smp_af)vkDestroySampler(s_dev,e->smp_af,NULL);
        e->set_af=VK_NULL_HANDLE;e->smp_af=VK_NULL_HANDLE;
        tex_hm_free(e);tex_xs_free(e);tex_gl_free(e);tex_shadow_release(e);
        if(e->set)vkFreeDescriptorSets(s_dev,s_dpool_tex,1,&e->set);
        if(e->smp)vkDestroySampler(s_dev,e->smp,NULL);
        if(e->view)vkDestroyImageView(s_dev,e->view,NULL);
        if(e->img)vkDestroyImage(s_dev,e->img,NULL);
        if(e->mem)vkFreeMemory(s_dev,e->mem,NULL);
        memset(e,0,sizeof *e);
    }
    s_tex_n=0;memset(loa_texture_hints,0,sizeof loa_texture_hints);
    s_hm_scratch=NULL;
    s_tex_plain_set=VK_NULL_HANDLE;s_tex_cur=NULL;s_tmpl_ok=0;
    if(index==8)s_ace_af=af[code];
    if(index==9&&!code)tex_hm_shutdown();
    if(index==12) {
        NkTexScaleConfig config=*nk_tex_scale_config();
        config.factor=code?code+1:0;config.budget_bytes=512ull<<20;
        nk_tex_scale_configure(&config);s_xs_factor=config.factor;
        s_loa_mips=(s_xs_factor||s_repl)!=0;
    }
    if(index==13)loa_live_pack_enabled=code;
    if(index==15)loa_mip_filter=code;
    fprintf(stderr,"LOA_LIVE: texture index=%d choice=%d; pending work drained and cached generations invalidated\n",index,code);
    return 1;
}
int loa_live_apply(int index,int code,char *error,size_t capacity) {
    if(error&&capacity)error[0]=0;
    if(index==2||index==3||index==4||index==5||index==6)return loa_live_present?loa_live_present(index,code,error,capacity):0;
    if(index==7)return loa_live_fsr?loa_live_fsr(code,error,capacity):0;
    if(index==1||index==10||index==11)return loa_live_rebuild_targets(index,code,error,capacity);
    if(index==14) {
        extern int loa_fps_set(int) __attribute__((weak));
        return loa_fps_set&&code>=0&&code<2?loa_fps_set(code?60:30):0;
    }
    return loa_live_texture(index,code,error,capacity);
}
