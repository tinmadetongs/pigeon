/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_TEST_MAIN baseline_crow
#include "ko_test.c"
static void wire(unsigned port,unsigned st,unsigned ms){
 fm1_ms=ms;
 if(port==1)midi_in_event(15u|(st<<8));
 else um_byte(st);
 events_block(CTL);
}
static int sounding(int part,int note,int pitch){
 for(int i=0;i<NVOICE;i++)if(trk[part].v[i].active && trk[part].v[i].gate && trk[part].v[i].note==note && ko_voice_transpose[part/2][i]==pitch)return 1;
 return 0;
}
int main(void){
 int bad=0;ui_power_on();memset(ko_flash,255,sizeof ko_flash);slc_store_boot();
 fixture(0,0);fixture(1,1);fixture(2,0);ko_product_boot();render_blocks(32);go_home();kb_boot_hold=0;
 for(int part=0;part<=2;part+=2){
  song.sel=part;track_t *t=&trk[part];ko_table_t tab={.n=1,.chop={{.a=0,.b=32768,.rsv=KO_GATE}}};ko_restore(&tab);
  t->p[P_SLEN]=16;t->p[P_SDIV]=2;t->p[P_SQNT]=1;memset(t->step,0,sizeof t->step);motion_clear(t);
  song.grid=0;ko.view=0;crow_cycle();uint32_t p=div_samples(2),blocks=(p+CTL/2)/CTL;
  song.rec=1u<<part;seq_start();render_blocks(1);fm1_in.notes=3;render_blocks(blocks*2);
  bad+=check("local keys 0 and 1 sound chromatic",sounding(part,0,0)&&sounding(part,1,1));
  fm1_in.notes=1;render_blocks(2*blocks);fm1_in.notes=0;render_blocks(1);
  printf("part %d step0 count %d notes %d/%d held %d/%d\n",part,t->step[0].n,t->step[0].note[0],t->step[0].note[1],ko_note_length(ko_note_data(&motion,t,0,0)),ko_note_length(ko_note_data(&motion,t,0,1)));
  bad+=check("separate lengths for chord releases",ko_note_length(ko_note_data(&motion,t,0,0))==4 && ko_note_length(ko_note_data(&motion,t,0,1))==2);
  seq_stop();song.rec=0;render_blocks(200);seq_start();render_blocks(3*blocks);
  bad+=check("replay sustains only the long note",sounding(part,0,0)&&!sounding(part,1,1));
  render_blocks(2*blocks);bad+=check("long note ends",!sounding(part,0,0));seq_stop();
  for(int w=6;w<=12;w=w==6?8:w+4){
   int ok=crow_keys()==w;
   for(int k=0;k<27;k++){
    fm1_in.notes=1u<<k;render_blocks(2);ok&=sounding(part,k,k%w);fm1_in.notes=0;render_blocks(2);
   }
   bad+=check("27 local keys follow group width",ok);crow_cycle();
  }
  seq_start();song.rec=1u<<part;render_blocks(1);
  input_on(t,60,100);render_blocks(3*blocks);seq_stop();input_off(t,60);
  int captured=0;for(int i=0;i<t->step[0].n;i++)if(t->step[0].note[i]==60)captured=ko_note_length(ko_note_data(&motion,t,0,i));
  bad+=check("stop closes held notes",captured==3);song.rec=0;
  memset(t->step,0,sizeof t->step);motion_clear(t);t->p[P_SLEN]=4;
  seq_start();render_blocks(3*blocks);song.rec=1u<<part;input_on(t,60,100);render_blocks(2*blocks);
  song.rec=0;render_blocks(1);input_off(t,60);seq_stop();
  bad+=check("disarm commits across pattern boundary",ko_note_length(ko_note_data(&motion,t,3,0))==2);
  tab.chop[0].rsv=KO_ONE;ko_restore(&tab);motion_clear(t);memset(t->step,0,sizeof t->step);
  seq_start();render_blocks(1);song.rec=1u<<part;input_on(t,60,100);render_blocks(blocks*2);input_off(t,60);seq_stop();song.rec=0;
  bad+=check("one shot stays a trigger",!ko_note_data(&motion,t,0,0));
  tab.chop[0].rsv=KO_GATE;ko_restore(&tab);crow_cycle();
  memset(t->step,0,sizeof t->step);ko.view=7;ko_seq[part].cursor=0;song.grid=5;
  host_notes=fm1_in.notes=1u<<2;ui_input();fm1_in.notes=0;ui_input();
  bad+=check("grid writes black and white keys in pitch order",t->step[0].n==1 && t->step[0].note[0]==2);
  song.grid=0;ko.view=0;
 }
 bad+=check("both songs enabled independently",crow_widths[0]==6 && crow_widths[1]==6);
 int stored=ko_store_sector(1);crow_widths[0]=crow_widths[1]=0;song.sel=0;ko_store_load();song.sel=2;ko_store_load();
 bad+=check("widths survive metadata reload",stored==3 && crow_widths[0]==6 && crow_widths[1]==6);
 song.sel=0;song.g[G_CLOCK]=0;menu_put(MI_MIDIIN,ROUTE_SYNC);events_block(CTL);
 project_t a,b;project_store_t wiredata;project_capture(&a);
 bad+=check("sync survives project pack",proj_pack(&wiredata,&a)&&proj_unpack(&b,wiredata.raw,sizeof wiredata)&&b.g[G_ROUTE]==ROUTE_SYNC);
 for(unsigned port=1;port<=2;port++){
  unsigned alt=3-port;transport_req=1;events_block(CTL);bad+=check("local play ignored",!song.playing);
  midi_seen=0;if(port==1)midi_in_event(9u|(0x90u<<8)|(64u<<16)|(96u<<24));else trs_note(0x90,64,96);events_block(CTL);
  bad+=check("sync filters channel input",!midi_seen&&!midi_note_get(0,64));
  wire(port,0xf8,10);bad+=check("pulse alone stays stopped",!song.playing);
  ko_seq[0].end_mode=1;bad+=check("sync forces clocked steps",!ko_seq_end(trk));
  wire(port,0xfa,20);wire(port,0xf8,20);transport_req=2;events_block(CTL);
  bad+=check("start captured and local stop ignored",song.playing && midi_clock.owner==port);
  wire(alt,0xfc,21);wire(alt,0xf8,22);bad+=check("other source isolated",song.playing&&!midi_clock.pos);
  for(int i=1;i<=13;i++)wire(port,0xf8,20+i*20);
  bad+=check("external pulses advance transport",song.playing && trk[0].seq_idx>=2 && song.g[G_BPM]==125);
  wire(port,0xfc,300);bad+=check("external stop",!song.playing);
  wire(port,0xfb,310);wire(port,0xf8,310);bad+=check("continue",song.playing);
  fm1_ms=840;events_block(CTL);bad+=check("lost clock stops",!song.playing);
 }
 menu_put(MI_MIDIIN,ROUTE_TRACK);events_block(CTL);transport_req=1;events_block(CTL);
 bad+=check("track restores local transport",song.playing);
 printf("Transport errors %d\n",bad);return !!bad;
}
