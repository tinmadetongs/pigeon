/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_TEST_MAIN base_ko_test
#include "ko_test.c"
static uint32_t port,now;
static void realtime(uint32_t st){
 fm1_ms=now;
 if(port==2)um_byte(st);else midi_in_event(15u|(st<<8));
 events_block(CTL);
}
static void clocks(int pulses){
 for(int i=0;i<pulses;i++){now+=20;realtime(0xf8);}
}
static void channel(uint32_t st,uint32_t note,uint32_t vel){
 if(port==2)trs_note(st,note,vel);else midi_in_event((st>>4)|(st<<8)|(note<<16)|(vel<<24));
 events_block(CTL);
}
int main(void){
 int bad=0;ui_power_on();memset(ko_states,0,sizeof ko_states);memset(ko_flash,255,sizeof ko_flash);
 slc_store_boot();fixture(0,0);fixture(1,1);fixture(2,0);ko_product_boot();ko_setup();render_blocks(64);
 song.sel=0;go_home();song.g[G_CLOCK]=0;song.g[G_SWING]=0;song.g[G_BPM]=125;
 menu_put(MI_TCH1,0);menu_put(MI_TCH2,1);menu_put(MI_TCH3,5);
 for(int k=0;k<3;k++){
  track_t *t=trk+k;memset(t->step,0,sizeof t->step);t->p[P_SLEN]=4;t->p[P_SDIV]=2;t->p[P_SQNT]=1;t->p[P_SSWING]=0;
 }
 trk[1].step[0]=(step_t){.time=ST_NOTE,.n=1,.note={60},.vel=100};ko_pattern_sel=0;ko_pattern_save();
 trk[1].step[0].note[0]=61;ko_pattern_sel=1;ko_pattern_save();
 for(int i=2;i<8;i++){trk[1].step[0].note[0]=60+i;ko_pattern_sel=i;ko_pattern_save();}
 ko_pattern_sel=0;press(B_SCL);press(B_SCL);
 bad+=check("empty compose",ko.view==9 && cs.compose && !cs.len);
 host_notes=fm1_in.notes=4;keyboard_block();frame();host_notes=fm1_in.notes=0;keyboard_block();frame();
 bad+=check("manual B advances",cs.len==1 && cs.data[0]==1 && cs.pos==1);
 press(B_LFO);press(B_LFO);ko_pattern_sel=0;cs.seed=0;
 press(B_PLAY);events_block(CTL);
 bad+=check("first pattern",cs.len==1 && cs.data[0]==0);
 #define ADVANCE() do{uint32_t d=div_samples(2);for(int j=0;j<4;j++){chain_tick(d);for(int k=0;k<3;k++)seq_tick(trk+k,d);}}while(0)
 ADVANCE();
 ko_pattern_keys(4);ko_pattern_keys(16);
 bad+=check("repeat and queue",cs.len==2 && !cs.data[1] && cs.next==2);
 ADVANCE();bad+=check("switch",cs.len==3 && cs.data[2]==2);
 press(B_PLAY);events_block(CTL);render_blocks(800);
 ko_arrange_turn(0,-1);press(B_OCTUP);bad+=check("insert",cs.len==4 && cs.data[3]==2);
 press(B_OCTDN);bad+=check("delete",cs.len==3 && cs.data[2]==2);
 ko_arrange_turn(3,1);bad+=check("dirty guard",!cs.slot);
 press(B_SAVE);bad+=check("save",!cs.dirty);
 cs_load(0);bad+=check("recall",cs.len==3 && cs.data[2]==2 && !cs.compose);
 for(int i=1;i<=3;i++){
 cs_load(i);for(int j=0;j<254;j++)cs_edit(0,(i+j)%8);
 cs_edit(0,1);bad+=check("bounded",cs.len==254);
 press(B_SAVE);bad+=check("save full",!cs.dirty);}
 ko_store_sector(1);
 for(int i=1;i<=3;i++){cs_load(i);int ok=cs.len==254;for(int j=0;j<254;j++)ok&=cs.data[j]==(i+j)%8;bad+=check("packed recall",ok);}
 cs_load(0);bad+=check("first preserved",cs.len==3);
 press(B_REC);press(B_FX);press(B_FX);bad+=check("clear",!cs.len && cs.compose);
 press(B_PLAY);events_block(CTL);
 for(int j=0;j<254;j++)ADVANCE();
 bad+=check("full live stop",!song.playing && cs.len==254);
 render_blocks(800);cs_load(0);cs.len=0;cs.compose=1;cs.pos=0;
 for(int i=0;i<3;i++)trk[i].p[P_SLEN]=64;
 ko_pattern_sel=0;ko_pattern_save();for(int i=0;i<30;i++)cs_edit(0,0);
 press(B_REC);press(B_PLAY);events_block(CTL);
 for(int i=0;i<479;i++)ADVANCE();
 bad+=check("30 x 64 last bar",song.playing && cs.pos==29 && cs.len==30);ADVANCE();
 bad+=check("30 x 64 ends exactly",!song.playing && cs.len==30);
 return bad!=0;
}
