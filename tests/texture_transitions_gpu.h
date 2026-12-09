/* Actual Vulkan mip sampling and readback; synthetic red/green/blue chain. */
#include <assert.h>
static uint32_t transition_cell(int smooth,int through,int mode,float bias) {
    char error[160];assert(loa_live_apply(15,smooth,error,sizeof error));
    xst_reset();
    const uint32_t address[]={XST_TEX,0x04090000u,0x040b0000u};
    const uint32_t colour[]={0xff0000ff,0xff00ff00,0xffff0000};
    for(int l=0;l<3;l++)loa_test_fill(address[l],(16>>l)*(16>>l),colour[l],0);
    xst_state(XST_BASE,XST_TEX,3,0,1);
    s_ge->vtype=through?1u<<23:0;
    s_ge->tex_filter=4;s_ge->tex_max_level=2;s_ge->tex_level_mode=mode;s_ge->tex_lod_bias=bias;s_ge->tex_lod_slope=1.f;
    for(int l=0;l<2;l++) {
        s_ge->tex_mip_addr[l]=address[l+1];s_ge->tex_mip_bufw[l]=8u>>l;
        s_ge->tex_mip_wlog2[l]=s_ge->tex_mip_hlog2[l]=(uint8_t)(3-l);
    }
    ge_state_note_external_write();
    GeVtx a,b;wrap_vtx(&a,8,8,0xffffffff);a.u=a.v=0;wrap_vtx(&b,24,24,0xffffffff);b.u=b.v=16;
    s_tmpl_ok=0;assert(hook_sprite(&a,&b,0)&&s_cur&&target_readback(s_cur));
    uint32_t pixel=((const uint32_t *)SR_HOST(XST_BASE))[16*XST_STRIDE+16];
    fprintf(stderr,"CELL smooth=%d through=%d mode=%d bias=%.2f pixel=%08x\n",smooth,through,mode,bias,pixel);
    return pixel;
}
int loa_texture_transitions_check(void) {
    assert(s_ready);
    for(int mode=0;mode<=2;mode+=2) {
        uint32_t original=transition_cell(0,0,mode,0.5f),smooth=transition_cell(1,0,mode,0.5f);
        int shift=mode==2?8:0;uint32_t first=0xffu<<shift,second=0xffu<<(shift+8);
        assert((original&0xffffff)==first||(original&0xffffff)==second);
        uint32_t blended=smooth>>shift;
        assert((blended&255)>100&&(blended&255)<155&&((blended>>8)&255)>100&&((blended>>8)&255)<155);
        assert(transition_cell(1,1,mode,0.5f)==transition_cell(0,1,mode,0.5f));
        assert((transition_cell(1,0,mode,0)&0xffffff)==first);
        assert((transition_cell(1,0,mode,1)&0xffffff)==second);
    }
    for(int mode=1;mode<=3;mode+=2)assert(transition_cell(1,0,mode,0.5f)==transition_cell(0,0,mode,0.5f));
    char error[100];assert(!loa_live_apply(15,2,error,sizeof error));
    puts("PASS: actual Vulkan automatic/slope 3D levels blend at half LOD; integer levels, through-mode UI and constant/reserved modes retain PSP sampling; live toggles invalidate cached generations");
    return 1;
}
int loa_custom_texture_check(void) {
    xst_reset();loa_test_fill(XST_TEX,256,0xff111111,0);
    xst_state(XST_BASE,XST_TEX,3,0,1);s_ge->vtype=0;ge_state_note_external_write();
    const char *folder=getenv("LOA_TEST_CUSTOM_PACK");assert(folder);
    char path[1024];
    if(getenv("LOA_TEST_CUSTOM_PREPARE")) {
        snprintf(path,sizeof path,"%s/textures.ini",folder);FILE *ini=fopen(path,"wb");assert(ini);
        uint64_t key=nk_texrepl_cache_key(XST_TEX,3,0x0404,0);
        uint32_t hash=nk_texrepl_quick_hash(SR_HOST(XST_TEX),1024,XST_TEX);
        fprintf(ini,"[options]\nhash=quick\n[games]\nNPJH50503=textures.ini\n[hashes]\n%016llx%08x=editable.png\n",(unsigned long long)key,hash);fclose(ini);
        uint32_t pixels[32*32];for(int i=0;i<32*32;i++)pixels[i]=0xff0000ff;
        snprintf(path,sizeof path,"%s/editable.png",folder);assert(synpng_write(path,32,32,pixels));return 1;
    }
    assert(s_repl); /* Loaded by production startup, including its VRAM budget. */
    uint32_t expected=(uint32_t)strtoul(getenv("LOA_TEST_CUSTOM_COLOUR"),NULL,16);
    (void)tex_get();loa_test_ready();
    assert(loa_test_draw(expected,"editable custom pack"));
    s_ge->vtype=1u<<23;ge_state_note_external_write();
    assert(loa_test_draw(0xff111111,"custom pack preserves through-mode UI"));
    s_ge->vtype=0;loa_test_fill(XST_TEX,256,0xff222222,0);ge_state_note_external_write();
    assert(loa_test_draw(0xff222222,"unmapped custom content falls back to original"));
    xst_reset();nk_texrepl_close(s_repl);s_repl=NULL;
    puts("PASS: editable custom PNG sampled by Vulkan; UI preserved and missing hash uses original texture");return 1;
}
