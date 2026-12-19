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
 track_t *t=trk;t->p[P_SLEN]=16;t->p[P_SGATE]=64;
 memset(&motion,0,sizeof motion);ko_seq[0].cursor=2;ko_seq[0].end_mode=0;
 t->step[2]=(step_t){.time=ST_NOTE,.n=2,.note={60,61},.vel=90};
 ko.view=14;press(B_OCTUP);
 bad+=check("OCT individual slot",cr_pick==1);
 ko_knob(0,1);ko.view=24;ko_knob(0,-1);ko.view=14;ko_knob(1,1);
 bad+=check("isolated overrides",motion_valid(&motion)&&motion.count==3 && t->step[2].vel==90);
 ko.view=7;press(B_OCTUP);
 bad+=check("double resolution",t->p[P_SLEN]==32 && t->p[P_SDIV]==3 && t->step[4].n==2 && motion.count==4);
 bad+=check("valid metadata",motion_valid(&motion));
 ko_pattern_sel=0;ko_pattern_save();
 bad+=check("saved",project_used(0));
 memset(&motion,0,sizeof motion);project_load(0);
 bad+=check("restored",motion.count==4 && motion_valid(&motion));
 seq_step(t,t->step+4,4,1000,0);
 bad+=check("separate gates pitch velocity",ko_note_job[0][0].pitch==-1 && ko_note_job[0][0].vel==91 && ko_note_job[0][1].vel==90 && ko_note_job[0][0].left==1015 && ko_note_job[0][1].left==1000);
 ko_note_clear(t,0);trk_all_off(t);
 crow_grid(t,-1);
 bad+=check("reversible grid",t->p[P_SLEN]==16 && t->step[2].n==2 && motion.count==3);
 t->p[P_SLEN]=33;crow_grid(t,1);
 bad+=check("overflow blocked",t->p[P_SLEN]==33 && t->step[2].n==2 && motion.count==3);
 t->p[P_SLEN]=16;t->step[1]=t->step[2];crow_grid(t,-1);
 bad+=check("off-grid protected",t->p[P_SLEN]==16 && t->step[1].n==2);
 seq_stop();transport_req=0;for(int k=0;k<3;k++)trk_all_off(trk+k);render_blocks(300);ko.view=0;song.sel=0;ko_restore(&(ko_table_t){.n=3,.chop={{.a=0,.b=100},{.a=100,.b=200},{.a=200,.b=300}}});
 ko_select(0);ko_copy_chop=1;press(B_ENV);
 bad+=check("ENV quick page",ko.view==20);
 press(B_REC);bad+=check("copy whole chop into target",ko.selected==1 && ko_table()->chop[1].a==0 && !song.rec);
 ko_copy_chop=2;ko_knob(2,-1);
 bad+=check("quick swap",ko_table()->chop[1].a==200 && ko.selected==2);
 ko_copy_chop=0;ko_knob(2,1);
 bad+=check("quick move",ko_table()->chop[2].a==200 && ko.selected==0);
 song.sel=1;ko.view=14;ko_seq[1].cursor=0;t=trk+1;t->step[0]=(step_t){.time=ST_NOTE,.n=2,.note={60,61},.vel=90};
 cr_pick=2;cr_turn(t,0,10);cr_turn(t,3,1);cr_turn(t,4,4);cr_turn(t,5,2);
 seq_step(t,t->step,0,1600,0);
 bad+=check("drum repeat, pitch, velocity and offset",ko_note_job[1][0].vel==90 && ko_note_job[1][1].vel==100 && ko_note_job[1][1].pitch==4 && ko_note_job[1][1].delay==200 && ko_note_job[1][2].delay==1000);
 ko_note_clear(t,0);trk_all_off(t);cr_turn(t,2,-100);seq_step(t,t->step,0,1600,0);
 bad+=check("individual chance",ko_note_job[1][0].vel==90 && !ko_note_job[1][1].on);
 ko_note_clear(t,0);trk_all_off(t);cr_turn(t,6,14);ko_fill=0;seq_step(t,t->step,0,1600,0);
 bad+=check("individual condition",!ko_note_job[1][1].on);
 return !!bad;
}
