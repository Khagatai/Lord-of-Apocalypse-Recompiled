/* SPDX-License-Identifier: GPL-3.0-or-later
 * Host enhancement: preserve guest mip levels/LOD, blend automatic 3D levels. */
#ifndef LOA_TEXTURE_TRANSITIONS_H
#define LOA_TEXTURE_TRANSITIONS_H
static int loa_mip_filter=-1;
static int loa_smooth_mips(void) {
    if(loa_mip_filter<0) {
        const char *v=getenv("LOA_MIP_FILTER");loa_mip_filter=0;
        if(v&&*v) {
            if(!strcmp(v,"smooth"))loa_mip_filter=1;
            else if(strcmp(v,"game")){fprintf(stderr,"LOA_MIP_FILTER: expected game or smooth\n");exit(EXIT_FAILURE);}
        }
    }
    return loa_mip_filter;
}
static int loa_smooth_mip_draw(uint32_t vtype,uint32_t mode) {
    return loa_smooth_mips() && !(vtype&(1u<<23)) && (mode==0u||mode==2u);
}
#endif
