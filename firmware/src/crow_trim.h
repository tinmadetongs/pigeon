/* SPDX-License-Identifier: GPL-3.0-only */
static int cr_x,cr_zoom;
static void cr_wave(int k,int d){
    int p=ko_kit_pad;
    const smp_zone_t *z=&usr_zone[1][p];
    int n=p<usr_nz[1]?z->n:0;
    if(n<=2){if(k<0)ko_line(100,"EMPTY PAD",T_MID);return;}
    int a=cuts[p].a,b=cuts[p].b?cuts[p].b:n;
    int span=clamp(n>>cr_zoom,1,n);
    if(span<216)span=n<216?n:216;
    int unit=(span+215)/216;
    cr_x=clamp(cr_x,0,n-span);
    if(k>=0){
        if(k==3){cr_zoom=clamp(cr_zoom+d,0,14);cr_x+=(span-clamp(n>>cr_zoom,n<216?n:216,n))/2;}
        else if(k==2)cr_x=clamp(cr_x+d*unit*12,0,n-span);
        else{
            if(k==0)a=clamp(a+d*unit,0,b-1);
            else b=clamp(b+d*unit,a+1,n);
            int point=k?b:a;
            if(point<cr_x || point>cr_x+span)cr_x=point-span/2;
            cr_seek(p,a,b);ko_states[0].dirty=1;ko_states[0].revision++;
        }
        ui.force=1;return;
    }
    ko_page("PAD / TRIM","K3 SCROLL / K4 ZOOM","EDIT BACK / HOLD OCT- CROP");
    ko_value(70,"START ",a);ko_value(178,"END ",b);
    voice_t v;memset(&v,0,sizeof v);
    cv_begin(216,72,T_BG);
    for(int x=0;x<216;x++){
        int lo=0,hi=0,l=cr_x+x*span/216,r=cr_x+(x+1)*span/216;
        while(v.ph[0]<(uint32_t)r){
            if(!(v.ph[0]&8191))fm1_wdt_feed();
            int y=sample_next(z,&v,0)>>10;
            if(v.ph[0]>(uint32_t)l){if(y<lo)lo=y;if(y>hi)hi=y;}
        }
        cv_rect(x,36-hi,1,hi-lo+1,l<b && r>a?T_THEME:T_DIM);
        if((l<=a && a<r) || (l<b && b<=r))cv_rect(x,0,1,72,T_ACCENT);
    }
    cv_blit(12,96);
}
