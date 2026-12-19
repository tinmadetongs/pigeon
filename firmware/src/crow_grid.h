/* SPDX-License-Identifier: GPL-3.0-only */
/* Stage the entire lane before publishing. Gate units stay on the source grid. */
static void crow_grid(track_t *t,int d){
    static const uint8_t order[]={9,8,7,6,0,1,2,3,4,5};
    int n=t->p[P_SLEN],div=t->p[P_SDIV],p=0,up=d>0;
    uint32_t base=trk_index(t)*64;
    if(transport_busy()){ui_message("STOP TO RESIZE");return;}
    while(p<10 && order[p]!=div)p++;
    int used=motion_count(t)!=0;
    for(int i=0;i<64;i++){
        step_t *s=t->step+i;
        if(s->vel || s->n || s->hit || s->time==ST_TIE || s->flags || s->probability)used=1;
    }
    if(!used){t->p[P_SDIV]=param_turn(track_desc(t,P_SDIV),div,d);return;}
    if(p>=10 || (up?(p==7 || p==9):(!p || p==8)))return;
    if(up && n>32){ui_message("EXCEEDS 64 STEPS");return;}
    if(!n || (!up && (n&1)) || track_swing(t) || ko_seq_end(t))goto reject;
    step_t out[64];memset(out,0,sizeof out);
    motion_store_t m=motion;
    m.count=0;
    for(int i=0;i<64;i++)step_clear(out+i);
    int shifts[64]={0};
    for(int i=0;i<motion.count;i++){
        motion_event_t e=motion.event[i];
        if((e.place&~63u)==base){
            int j=e.place&63;
            if(j>=n || (!up && (j&1)))goto reject;
            if(MOTION_ID(&e)==P_AMODE){shifts[j]=e.value;continue;}
            if(MOTION_ID(&e)>=P_NOTE0 && MOTION_ID(&e)<=P_NOTE3){
                int off=ko_note_nudge(e.value+64);
                if(!up && (off&1))goto reject;
                off=up?off*2:off/2;
                if(off< -8 || off>7)goto reject;
                e.value=(e.value&~15)|(off&15);
            }
            if(MOTION_ID(&e)>=P_SLCR+12 && MOTION_ID(&e)<=P_M4AMT && e.value>1)goto reject;
            e.place=base+(up?2*j:j/2);
        }
        m.event[m.count++]=e;
    }
    for(int i=0;i<64;i++){
        step_t s=t->step[i];
        if(!s.n && !s.hit && s.time!=ST_TIE && !s.flags && !s.probability && !s.vel)continue;
        if(s.hit || i>=n || (!up && (i&1)) || s.time==ST_TIE || (s.flags&SF_SLIDE) || step_ratchet(&s)>1)goto reject;
        int v=step_nudge(&s),j=up?2*i:i/2;
        if(!up && (v&1))goto reject;
        v=up?2*v:v/2;
        if(v>7 || v< -8)goto reject;
        step_set_nudge(&s,v);
        out[j]=s;
        int shift=shifts[i]+d;
        if(s.n && shift){
            if(m.count>=MOTION_MAX){ui_message("LOCK MEMORY FULL");return;}
            if(shift>7 || shift< -7)goto reject;
            motion_event_t *e=m.event+m.count++;
            e->place=base+j;e->param=MOTION_LOCK|P_AMODE;e->value=shift;
        }
    }
    step_undo_take(t,0);
    fm1_irq_off();
    for(int i=0;i<64;i++)t->step[i]=out[i];
    motion=m;t->p[P_SLEN]=up?n*2:n/2;t->p[P_SDIV]=order[p+d];
    ko_seq[song.sel].cursor=up?ko_seq[song.sel].cursor*2:ko_seq[song.sel].cursor/2;
    fm1_irq_on();
    motion_undo_done(t);return;
reject:ui_message("CANNOT FIT GRID");
}
