/* SPDX-License-Identifier: GPL-3.0-only */
/* Small, labelled pages: one gesture to select, duplicate or append a phrase. */
static void ko_mixer_turn(uint32_t k,int32_t steps)
{
    uint32_t id=ko.view==10?P_LEVEL:ko.view==11?P_DLY:ko.view==12?P_CHOR:P_REV;
    track_t *t=k<SAMPLER_PARTS?&trk[k]:TSEL;
    if(k==3) id=P_PAN;
    const param_desc_t *pd=track_desc(t,id);
    t->p[id]=(int16_t)param_turn(pd,t->p[id],steps);motion_capture(t,id,t->p[id]);
}
static void ko_mixer_draw(void)
{
    uint32_t id=ko.view==10?P_LEVEL:ko.view==11?P_DLY:ko.view==12?P_CHOR:P_REV;
    ko_page(ko.view==10?"MIXER / LEVEL":ko.view==11?"MIXER / DELAY":ko.view==12?"MIXER / CHORUS":"MIXER / REVERB", ko.view==10?"SEL BUSES / K4 PAN":"K4 PAN: SELECTED TRACK", "ARP NEXT / EDIT BACK");
    ko_fx_number(0,"K1 SONG 1",trk[0].p[id],"",127);ko_fx_number(1,"K2 DRUM KIT",trk[1].p[id],"",127);
    ko_fx_number(2,"K3 SONG 2",trk[2].p[id],"",127);ko_fx_number(3,"K4 PAN",TSEL->p[P_PAN],"",0);
}
static void ko_pattern_tiles(int force)
{
    static uint8_t previous[8]={255,255,255,255,255,255,255,255};
    for(uint32_t i=0;i<8;i++) {
        uint8_t flags=(uint8_t)(((ko_pattern_mask>>i)&1u) | ((ko_pattern_sel==i)<<1) |
            ((chain.running && ko_launch_mode && ko_pattern_active==i)<<2) |
            ((ko_launch_pending==i && (ui.frame&8u))<<3));
        if(!force && previous[i]==flags) continue;previous[i]=flags;
        uint16_t bg=flags&4?T_ACCENT:flags&2?T_THEME:T_BG;
        uint16_t ink=flags&6?T_BG:flags&1?T_THEME:T_MID;
        char name[2]={(char)('1'+i),0};
        cv_begin(25,62,T_BG);
        cv_rect(0,0,25,1,ink);cv_rect(0,61,25,1,ink);cv_rect(0,0,1,62,ink);cv_rect(24,0,1,62,ink);
        if(flags&6)cv_rect(1,1,23,60,bg);
        cv_text_in(0,12,25,&AF_M,name,ink,bg);
        cv_text_in(0,42,25,&AF_S,flags&1?"*":"-",ink,bg);
        if(flags&8) cv_rect(0,59,25,2,T_ACCENT);
        cv_blit(9+i*28,70);
    }
}
static void ko_arrange_draw(int force)
{
    char text[48];
    if(ko.view==8) {
        ko_line(29,"PATTERNS / ALL TRACKS",T_THEME);
        str_cpy(text,"SELECT ",sizeof text);uint32_t n=str_len(text);text[n]=(char)('1'+ko_pattern_sel);text[n+1]=0;
        str_cpy(text+str_len(text),ko_phrase_dirty()?" / UNSAVED":(ko_pattern_mask&(1u<<ko_pattern_sel))?" / SAVED":" / EMPTY",sizeof text-str_len(text));
        if(ko_copy_slot<8) {str_cpy(text+str_len(text)," / CLIP ",sizeof text-str_len(text));n=str_len(text);text[n]=(char)('1'+ko_copy_slot);text[n+1]=0;}
        ko_line(49,text,T_MID);
        if(ko_launch_pending<8) {str_cpy(text,chain_config.rsv[0]==1?"PATTERN END: ":"NEXT BAR: ",sizeof text);n=str_len(text);text[n]=(char)('1'+ko_launch_pending);text[n+1]=0;}
        else if(chain.running && ko_launch_mode) {str_cpy(text,song.playing?"PLAYING: ":"PAUSED: ",sizeof text);n=str_len(text);text[n]=(char)('1'+ko_pattern_active);text[n+1]=0;}
        else str_cpy(text,"KEYS 1-8 SELECT",sizeof text);
        ko_pattern_prompt(text,sizeof text);
        ko_line(140,text,T_MID);
        ko_pattern_tiles(force);
        ko_line(158,song.playing?"K2 BAR- / PATTERN END+":"K1 SLOT / K2 COPY FROM",T_MID);
        ko_line(176,"K3 BAR- / PATTERN END+",T_MID);
        ko_line(194,"FX COPY / LFO PASTE",T_MID);
        ko_line(205,!CROW_EXTERNAL?"SAVE ALL / PLAY LOOP":song.playing?(ko_launch_mode?"SYNC / K2 LAUNCH":"STOP THEN ARM PATTERNS"):chain_busy()?"ARMED / PLAY CANCEL":"PLAY ARM / MIDI START",T_MID);
        ko_line(224,"SEL SONG / EDIT BACK",T_MID);
    } else {
        uint32_t pos=cs.pos,len=cs.len;
        char label[32]="SONG 1  *  COMPOSE", pattern[2]={0},next[2]={0};
        label[5]+=(char)cs.slot;
        if(!cs.dirty)label[8]=' ';
        if(!cs.compose)str_cpy(label+11,"PERFORM",8);
        label[18]=32;fmt_int(label+19,len);
        ko_line(29,label,T_THEME);
        uint32_t pick=pos<len?cs.data[pos]:cs.seed;
        pattern[0]='1'+pick;
        uint32_t queued=cs.next;
        if(queued<8)next[0]='1'+queued;
        else if(pos>=len && len)next[0]=49+cs.data[0];else if(pos+1u<len)next[0]='1'+cs.data[pos+1u];
        else if(cs.compose && len<CS_MAX)next[0]=pattern[0];
        else if(CROW_EXTERNAL && !cs.compose && len)next[0]='1'+cs.data[0];
        const char *status=cs.confirm==1?"FX AGAIN: CLEAR SONG":cs.confirm==2?"LFO AGAIN: RELOAD":
            cs.active?(song.playing?(cs.compose && pos+1u==len?"RECORD / KEYS 1-8 NEXT":"PLAYING"):"ARMED / PLAY CANCEL"):
            len==CS_MAX?"FULL / 254 STEPS":pos>=len?(len?"END / PLAY FROM 1":"END / K2 FIRST PATTERN"):cs.compose?"KEYS 1-8 WRITE":"PLAY FROM STEP 1";
        ko_page(status,"REC MODE / OCT+ INS / OCT- DEL","K4 SONG / SAVE / SEL BACK");
        ko_fx_number(0,"K1 STEP",pos==CS_MAX?pos:pos+1,"",0);
        ko_card(1,"K2 PATTERN",pos>=len && !cs.compose?"END":pattern);
        ko_fx_number(2,"K3 TEMPO",song.g[G_BPM],"",0);
        ko_card(3,"NEXT",next[0]?next:"END");
    }
}
