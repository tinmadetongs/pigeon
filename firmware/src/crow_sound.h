/* SPDX-License-Identifier: GPL-3.0-only */
static uint8_t cr_pick;
static int cr_slot(void){
    step_t *s=TSEL->step+ko_seq[song.sel].cursor;
    return cr_pick && cr_pick<=s->n && cr_pick<=4 ? cr_pick-1:-1;
}
static const char *cr_label(void){
    static char label[32];
    int z=cr_slot();
    if(z<0)return "OCT +/- ALL SOUNDS";
    str_cpy(label,"OCT +/- NOTE ",sizeof label);
    fmt_int(label+13,TSEL->step[ko_seq[song.sel].cursor].note[z]);
    return label;
}
static void cr_turn(track_t *t,int k,int d){
    if(transport_busy()){ui_message("STOP TO EDIT STEP");return;}
    int i=ko_seq[song.sel].cursor,z=cr_slot(),rc;
    step_t n=t->step[i];
    int16_t gate=t->p[P_SGATE],pitch=0;
    motion_lock_get(t,i,P_SGATE,&gate);motion_lock_get(t,i,P_TRANS,&pitch);
    cr_read(&motion,t,i,z,&n,&gate,&pitch);
    step_undo_take(t,0x8000|(z<<10)|(k<<6)|i);
    if(k==5){
        uint32_t data=ko_note_data(&motion,t,i,z);
        rc=ko_note_put(t,i,z,(data&~15u)|(clamp(ko_note_nudge(data)+d,-8,7)&15));
        if(!rc)t->p[P_SQNT]=0;
    }else{
        int v;
        if(!k)v=clamp((n.vel?n.vel:96)+d,1,127);
        else if(k==1)v=clamp(gate+d,1,127);
        else if(k==3)v=clamp((int)step_ratchet(&n)+d,1,4);
        else if(k==4)v=clamp(pitch+d,-24,24);
        else{
            if(k==2)step_set_chance(&n,clamp((int)step_chance(&n)+d,0,100));
            else step_set_condition(&n,clamp((int)step_condition(&n)+d,0,KO_CONDITIONS));
            v=n.probability;k=2;
        }
        rc=motion_set_lock(t,i,(k==4?P_ARATE:P_SLCR+k*4)+z,v);
    }
    if(rc)ui_message("LOCK STORAGE FULL");
    motion_undo_done(t);ui.force=1;
}
