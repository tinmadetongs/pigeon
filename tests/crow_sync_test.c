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
 bad+=check("two saved patterns",ko_pattern_mask==3);ko_pattern_sel=0;
 trk[1].step[0].note[0]=67;ko_pattern_sel=7;ko_pattern_save();ko_pattern_sel=0;
 for(port=1;port<=2;port++)for(int mode=6;mode<=7;mode++){
  printf("Port %u mode %d\n",port,mode);
  menu_put(MI_MIDIIN,mode);events_block(CTL);now=fm1_ms+5;
  project_t pr,loaded;project_store_t image;project_capture(&pr);
  bad+=check("clock mode round trips",proj_pack(&image,&pr)&&proj_unpack(&loaded,image.raw,sizeof image)&&loaded.g[G_ROUTE]==mode);
  cs_load(0);cs.compose=0;cs.len=3;cs.data[0]=cs.data[1]=0;cs.data[2]=1;
  ko.view=9;press(B_PLAY);events_block(CTL);press(B_PLAY);events_block(CTL);
  bad+=check("cancel before start",!transport_busy());press(B_PLAY);events_block(CTL);
  bad+=check("PLAY arms without running",chain.armed && !song.playing);
  clocks(3);bad+=check("clocks alone stay stopped",!song.playing);
  realtime(0xfa);realtime(0xf8);
  bad+=check("starts A with two repeats",chain.running && !ko_launch_mode && cs.pos==0 && seq_steps(trk+1)[0].note[0]==60);
  uint32_t queued=mi_w;
  channel(0xc5,42,0);channel(0xb5,64,127);channel(0xe5,0,125);
  bad+=check("program changes, pedal and bend are filtered",queued==mi_w && !midi_ch[5].pedal);
  channel(0x94,63,95);bad+=check("unassigned channel 5 stays silent",!midi_note_get(4,63));
  channel(0x95,60,96);bad+=check("live channel 6 follows route",midi_note_get(5,60)==(mode==7?3:0));
  if(mode==7){int sounding=0;for(int j=0;j<NVOICE;j++)sounding|=trk[2].v[j].active && trk[2].v[j].gate;bad+=check("song 2 voice sounds over arrangement",sounding);}
  int drum=0;for(int j=0;j<NVOICE;j++)drum|=trk[1].v[j].active;
  bad+=check("drums actually sound on the sequenced lane",drum);
  channel(0x85,60,0);bad+=check("note off clears ownership",!midi_note_get(5,60));
  press(B_PLAY);events_block(CTL);bad+=check("PLAY does not stop external run",song.playing);
  clocks(24);bad+=check("A repeats exactly once",cs.pos==1);
  clocks(24);bad+=check("advances to B",cs.pos==2 && seq_steps(trk+1)[0].note[0]==61);
  clocks(7);uint32_t pos=trk[0].seq_pos,step=trk[0].seq_idx;
  realtime(0xfc);clocks(3);bad+=check("stopped clock holds B",!song.playing && cs.pos==2 && trk[0].seq_idx==step && trk[0].seq_pos==pos);
  realtime(0xfb);realtime(0xf8);bad+=check("continue resumes B",song.playing && cs.pos==2 && trk[0].seq_idx==step);
  clocks(17);bad+=check("B loops to A with repeat restored",song.playing && cs.pos==0);
  clocks(72*3+48);bad+=check("multiple complete rounds",cs.pos==2 && song.playing);
  realtime(0xfc);realtime(0xfa);realtime(0xf8);bad+=check("new Start rewinds",cs.pos==0);
  realtime(0xfc);press(B_PLAY);events_block(CTL);bad+=check("disarm releases editor",!transport_busy());
  cs_load(0);cs.seed=0;press(B_PLAY);events_block(CTL);realtime(0xfa);realtime(0xf8);ko_pattern_keys(4096);clocks(24);
  bad+=check("external live compose",cs.len==2 && cs.data[0]==0 && cs.data[1]==7);
  realtime(0xfc);press(B_PLAY);events_block(CTL);
  ko.view=8;ko_pattern_sel=0;chain_config.rsv[0]=1;press(B_PLAY);events_block(CTL);
  bad+=check("arm A-D launcher",chain.armed && ko_launch_ready && ko_launch_mode);
  realtime(0xfb);realtime(0xf8);host_notes=fm1_in.notes=1u<<2;ui_input();fm1_in.notes=0;ui_input();
  bad+=check("queue B on second white key",ko_launch_pending==1 && ko_pattern_active==0);
  clocks(23);bad+=check("queued until pattern end",ko_pattern_active==0);
  clocks(1);bad+=check("B launched on boundary",ko_pattern_active==1 && seq_steps(trk+1)[0].note[0]==61);
  ko_arrange_turn(1,-1);ko_pattern_keys(1u);clocks(95);
  bad+=check("bar launch still waiting",ko_pattern_active==1);clocks(1);
  bad+=check("bar launch A",ko_pattern_active==0);
  fm1_ms=now+501;events_block(CTL);bad+=check("lost clock pauses",!song.playing);
  press(B_PLAY);events_block(CTL);ko_pattern_poll();bad+=check("pattern disarm",!transport_busy());
 }
 printf("SYNC errors %d\n",bad);return bad!=0;
}
