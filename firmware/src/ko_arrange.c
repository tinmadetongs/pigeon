/* SPDX-License-Identifier: GPL-3.0-only */
/* Main-loop pattern editing; project slots 1-8 retain the existing FUNA ABI. */
static chain_pattern_t ko_clipboard;
static uint8_t ko_clip_valid,ko_paste_target=255;
static uint32_t ko_paste_fingerprint,ko_paste_clip;
static uint32_t ko_saved_fingerprint,ko_discard_fingerprint;
static uint8_t ko_fingerprint_valid,ko_discard_target=255;
static uint32_t ko_hash_bytes(uint32_t h,const void *data,uint32_t bytes){const uint8_t *p=data;while(bytes--)h=(h^*p++)*16777619u;return h;}
static uint32_t ko_phrase_fingerprint(void){
 uint32_t h=2166136261u;
 for(uint32_t k=0;k<SAMPLER_PARTS;k++){
  h=ko_hash_bytes(h,trk[k].step,sizeof trk[k].step);
  for(uint32_t j=0;j<4;j++){int16_t v=motion_base_value(&trk[k],P_SLEN+j);h=ko_hash_bytes(h,&v,sizeof v);}
  h=ko_hash_bytes(h,&trk[k].p[P_SQNT],sizeof trk[k].p[P_SQNT]);
 }
 h=ko_hash_bytes(h,&motion,sizeof motion);return ko_hash_bytes(h,&chain_config,sizeof chain_config);
}
static void ko_pattern_prompt(char *text,uint32_t size) {
    if(ko_discard_target<8 && ko_discard_fingerprint==ko_phrase_fingerprint()){
        str_cpy(text,"LOAD 1? AGAIN / SAVE TO KEEP",size);if(size>5)text[5]=(char)('1'+ko_discard_target);
    }else if(ko_paste_target==ko_pattern_sel && ko_paste_fingerprint==ko_phrase_fingerprint()){
        str_cpy(text,"PASTE TO 1? LFO AGAIN",size);if(size>9)text[9]=(char)('1'+ko_pattern_sel);
    }
}
static void ko_phrase_clean(void){ko_saved_fingerprint=ko_phrase_fingerprint();ko_fingerprint_valid=1;ko_discard_target=ko_paste_target=255;}
static int ko_phrase_dirty(void){return !ko_fingerprint_valid || ko_saved_fingerprint!=ko_phrase_fingerprint() || !(ko_pattern_mask&(1u<<ko_pattern_sel));}
static void ko_pattern_refresh(void)
{
    if(transport_busy()) return;
    ko_pattern_mask=0;
    for(uint32_t i=0;i<8;i++) {
        if(project_used(i)) ko_pattern_mask|=(uint8_t)(1u<<i);
#if FELUCCA_KO_STORAGE
        ko_pcm_poll();
#endif
    }
}
static void ko_pattern_preload(void)
{
    if(transport_busy()) return;
    ko_launch_ready=0;ko_launch_pending=255;ko_launch_mode=0;ko_bar_pos=0;
    ko_pattern_refresh();
    for(uint32_t i=0;i<8;i++) if(ko_pattern_mask&(1u<<i)) {
        if(!chain_copy_source(i)) ko_pattern_mask&=(uint8_t)~(1u<<i);
#if FELUCCA_KO_STORAGE
        ko_pcm_poll();
#endif
    }
    RING_PUBLISH();ko_launch_ready=ko_pattern_mask!=0;
}
static void ko_pattern_apply(const chain_pattern_t *p)
{
    /* Stopped: audio voices do not read the editable step array. Keep samples,
     * chop edits, levels, mutes and FX, and replace only phrase data. */
    for(uint32_t k=0;k<SAMPLER_PARTS;k++) {
        motion_restore(&trk[k]);
        memcpy(trk[k].step,p->step[k],sizeof trk[k].step);
        memcpy(&trk[k].p[P_SLEN],p->timing[k],sizeof p->timing[k]);
        trk[k].p[P_SQNT]=p->qnt[k];
        ko_seq[k].enabled=1;ko_seq[k].cursor=0;ko_pass[k]=0;ko_pass_started[k]=0;
        pat_sig[k]=~steps_sig(&trk[k]);
    }
    motion=p->motion;undo.trk=0;pat_from_set(0);ui.force=1;
}
static void ko_pattern_poll(void)
{
    if(ko.view!=8)ko_paste_target=ko_discard_target=255;
    uint32_t slot=ko_pattern_commit;
    if(slot<8 && !transport_busy()) {
        ko_pattern_commit=255;ko_pattern_sel=(uint8_t)slot;
        ko_pattern_apply(&chain.source[slot]);pat_from_set(slot+1u);ko_phrase_clean();
    }
}
static int ko_pattern_select(uint32_t slot)
{
    if(slot>=8u) return 0;
    if(transport_busy()) {
        if(!song.playing || !ko_launch_ready || (chain.running && !ko_launch_mode)) {ui_message(CROW_EXTERNAL?"STOP / ARM PATTERNS":"STOP / PLAY PATTERNS");return 0;}
        if(!(ko_pattern_mask&(1u<<slot))) {ui_message("EMPTY PATTERN");return 0;}
        if(ko_launch_pending==slot){ko_launch_pending=255;ui.force=1;ui_message("LAUNCH CANCELLED");return 1;}
        ko_pattern_sel=(uint8_t)slot;RING_PUBLISH();ko_launch_pending=(uint8_t)slot;
        ui.force=1;ui_message(chain_config.rsv[0]==1?"QUEUED: PATTERN END":"QUEUED: NEXT BAR");return 1;
    }
    ko_pattern_sel=(uint8_t)slot;
    if(!project_used(slot) || !chain_copy_source(slot)) {ui.force=1;ui_message("EMPTY / SAVE TO STORE");return 0;}
    ko_pattern_apply(&chain.source[slot]);pat_from_set(slot+1u);ko_phrase_clean();ui_message("PATTERN SELECTED");return 1;
}
/* UI-only guard: internal launch/restore paths keep their existing behavior. */
static int ko_pattern_request(uint32_t slot){
 ko_paste_target=255;
 if(slot>=8)return 0;
 if(!transport_busy() && (ko_pattern_mask&(1u<<slot)) && ko_phrase_dirty()){
  uint32_t fingerprint=ko_phrase_fingerprint();
  if(ko_discard_target!=slot || ko_discard_fingerprint!=fingerprint){ko_discard_target=slot;ko_discard_fingerprint=fingerprint;ui_message("UNSAVED: AGAIN TO LOAD");ui.force=1;return 0;}
 }
 ko_discard_target=255;return ko_pattern_select(slot);
}
static void ko_pattern_copy(void)
{
    if(transport_busy()) {ui_message("STOP TO COPY");return;}
    for(uint32_t k=0;k<CHAIN_PARTS;k++) {
        memcpy(ko_clipboard.step[k],trk[k].step,sizeof trk[k].step);
        for(uint32_t j=0;j<4;j++) ko_clipboard.timing[k][j]=motion_base_value(&trk[k],P_SLEN+j);
        ko_clipboard.qnt[k]=(uint8_t)trk[k].p[P_SQNT];
    }
    ko_clipboard.motion=motion;ko_clip_valid=1;ko_copy_slot=ko_pattern_sel;ko_paste_target=255;
    ui.force=1;ui_message("PATTERN COPIED");
}
static void ko_pattern_save(void)
{
#if defined(CROW_LIMIT)
    if(ko_pattern_sel>=4 && crow_capacity>CROW_LIMIT){ui_message("REDUCE SAMPLE BANK");return;}
#endif
    if(transport_busy()) {ui_message("STOP TO SAVE");return;}
    if(voices_busy()) {ui_message("RELEASE PADS TO SAVE");return;}
    if(!project_save(ko_pattern_sel)) {ko_pattern_refresh();ko_phrase_clean();char label[]="SAVED ALL TRACKS TO 1";label[sizeof label-2]=(char)('1'+ko_pattern_sel);ui_message(label);}
    ui.force=1;
}
static void ko_pattern_paste(void)
{
    if(transport_busy()) {ui_message("STOP TO PASTE");return;}
    if(voices_busy()) {ui_message("RELEASE PADS TO PASTE");return;}
    if(!ko_clip_valid) {ui_message("COPY A PATTERN FIRST");return;}
    uint32_t fingerprint=ko_phrase_fingerprint(),clip=ko_hash_bytes(2166136261u,&ko_clipboard,sizeof ko_clipboard);
    if((ko_pattern_mask&(1u<<ko_pattern_sel)) || ko_phrase_dirty()){
        if(ko_paste_target!=ko_pattern_sel || ko_paste_fingerprint!=fingerprint || ko_paste_clip!=clip){
            ko_paste_target=ko_pattern_sel;ko_paste_fingerprint=fingerprint;ko_paste_clip=clip;ko_discard_target=255;
            char label[]="PASTE ALL TO A? AGAIN=YES";label[13]=(char)('1'+ko_pattern_sel);ui_message(label);ui.force=1;return;
        }
    }
    ko_paste_target=255;ko_pattern_apply(&ko_clipboard);ko_pattern_save();
}
static void cs_load(uint32_t slot){
    cs.slot=slot;cs.len=cs.pos=cs.confirm=cs.dirty=0;cs.loaded=1;cs.next=255;
    if(cs_io)cs_io(0);
    cs.seed=cs.len?cs.data[0]:ko_pattern_sel;
    cs.compose=!cs.len;ui.force=1;
}
static void cs_edit(int action,uint32_t pick){
    if(transport_busy() || !cs.compose)return;
    uint32_t i=cs.pos;
    cs.confirm=0;
    if(action<0){
        if(i>=cs.len)return;
        cs.len--;
        for(uint32_t j=i;j<cs.len;j++)cs.data[j]=cs.data[j+1];
    }else{
        if(i>=CS_MAX || (action && cs.len>=CS_MAX)){ui_message("SONG FULL");return;}
        if(action){
            for(uint32_t j=cs.len;j>i;j--)cs.data[j]=cs.data[j-1];
            cs.len++;
        }else if(i==cs.len)cs.len++;
        cs.data[i]=cs.seed=pick;
        if(!action)cs.pos=i+1u;
    }
    cs.dirty=1;ui.force=1;
}
static void cs_button(uint32_t b){
    ui.force=1;
    if(b==B_REC){
        cs.confirm=0;
        if(cs.active && song.playing && cs.compose){cs.compose=0;cs.next=255;return;}
        if(!transport_busy()){cs.compose^=1;cs.pos=0;}
        return;
    }
    if(transport_busy()){ui_message("STOP / DISARM FIRST");return;}
    if(b==B_SAVE){
        cs.confirm=0;
        if(voices_busy()){ui_message("RELEASE KEYS");return;}
        if(cs_io && cs_io(1)){cs.dirty=0;ui_message("SONG SAVED");}
        else ui_message("SONG SAVE FAILED");
    }else if(b==B_OCTUP || b==B_OCTDN){
        cs_edit(b==B_OCTUP?1:-1,cs.pos<cs.len?cs.data[cs.pos]:cs.seed);
    }else if(b==B_FX || b==B_LFO){
        uint8_t cmd=b==B_FX?1:2;
        if(cs.confirm!=cmd){cs.confirm=cmd;return;}
        if(cmd==2)cs_load(cs.slot);
        else {cs.len=cs.pos=cs.confirm=0;cs.dirty=cs.compose=1;}
    }
}
static void ko_arrange_turn(uint32_t k,int32_t steps){
    if(!steps)return;
    if(ko.view==18){
        if(!transport_busy() && !k)chain_config.rsv[0]=(uint8_t)(steps>0);
        ui.force=1;return;
    }
    if(ko.view==8) {
        if(!k) ko_pattern_request((uint32_t)clamp((int32_t)ko_pattern_sel+steps,0,7));
        else if(k==1) {
            if(transport_busy()) {chain_config.rsv[0]=(uint8_t)(steps>0);ui.force=1;ui_message(steps>0?"AT PATTERN END":"AT NEXT BAR");return;}
            uint32_t slot=(uint32_t)clamp((ko_copy_slot<8?ko_copy_slot:0)+steps,0,7);
            if(project_used(slot) && chain_copy_source(slot)) {ko_clipboard=chain.source[slot];ko_clip_valid=1;ko_copy_slot=(uint8_t)slot;ko_paste_target=255;ui_message("SAVED PATTERN COPIED");}
            else ui_message("EMPTY PATTERN");
        } else if(k==2){if(!transport_busy())chain_config.rsv[0]=steps>0;}
        else if(k==3) {if(steps>0) ko_pattern_paste();else ko_pattern_copy();}
    }else{
        if(transport_busy())return;
        cs.confirm=0;
        if(k==3){
            if(cs.dirty){ui_message("SAVE OR RELOAD FIRST");return;}
            cs_load(clamp((int32_t)cs.slot+steps,0,3));
        }else if(k==2 && !CROW_EXTERNAL){
            song.g[G_BPM]=clamp(song.g[G_BPM]+steps,40,240);cs.dirty=1;
        }else if(cs.compose){
            if(!k)cs.pos=clamp((int32_t)cs.pos+steps,0,cs.len);
            else if(k==1){
                uint32_t idx=cs.pos<cs.len?cs.data[cs.pos]:cs.seed;
                cs.seed=clamp((int32_t)idx+steps,0,7);
                if(cs.pos<cs.len){cs.data[cs.pos]=cs.seed;cs.dirty=1;}
            }
        }
    }
    ui.force=1;
}
static void ko_pattern_keys(uint32_t notes)
{
    for(uint32_t key=0;key<27;key++) if((notes>>key)&1u) {
        int32_t pad=ko_pad(key);if(pad<0)continue;
        if(pad>7)continue;
        if(ko.view==8){ko_pattern_request(pad);continue;}
        if(!(ko_pattern_mask&(1u<<pad))){ui_message("EMPTY PATTERN");continue;}
        if(cs.active && song.playing && cs.compose){
            if(cs.pos+1u==cs.len && cs.len<CS_MAX)cs.next=pad;
            else ui_message("AT END ONLY");
        }else if(!transport_busy() && cs.compose)cs_edit(0,pad);
        else ui_message("REC FOR COMPOSE");
    }
}
static int ko_pattern_start(int arrangement)
{
    if(transport_busy()) return 0;
    ko_pattern_preload();
    if(arrangement){
        cs.confirm=0;
        cs.start=cs.compose && cs.pos<cs.len?cs.pos:0;
        if(!cs.compose && !cs.len){ui_message("EMPTY SONG");return 0;}
        uint32_t used=cs.start==cs.len?(1u<<cs.seed):0;
        for(uint32_t i=0;i<cs.len;i++)used|=1u<<cs.data[i];
        if(used&~ko_pattern_mask){ui_message("MISSING PATTERN");return 0;}
        for(uint32_t i=0;i<8;i++)if(ko_pattern_mask&(1u<<i)){
            uint32_t longest=0;cs.clock[i]=0;
            for(uint32_t k=0;k<SAMPLER_PARTS;k++){
                const chain_pattern_t *p=&chain.source[i];
                uint32_t length=p->timing[k][0],duration=length*div_samples(p->timing[k][1]);
                for(uint32_t j=0;j<length;j++)if(p->step[k][j].time==ST_NOTE && p->step[k][j].n){
                    if(duration>longest){cs.clock[i]=k;longest=duration;}break;
                }
            }
        }
        chain_defaults(&chain.config);chain.config.count=1;
        ko_launch_ready=0;cs.active=1;cs.next=255;
        RING_PUBLISH();chain.armed=1;transport_req=1;ui.force=1;return 1;
    }
    if(!(ko_pattern_mask&(1u<<ko_pattern_sel))) {ui_message("EMPTY PATTERN");return 0;}
    chain.config.rsv[1]=0;chain.config.count=1;chain.config.row[0]=chain_row_of(ko_pattern_sel,1);
    ko_launch_mode=1;RING_PUBLISH();chain.armed=1;transport_req=1;ui.force=1;return 1;
}
