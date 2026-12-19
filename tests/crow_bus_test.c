/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_RECLAIM_MAIN prior_tests
#include "ko_reclaim_test.c"
static int32_t output[2*CTL];
static void bus_blocks(int count){while(count--)mix_block(output,CTL);}
static int any_signal(int32_t *b){for(int i=0;i<CTL;i++)if(b[i])return 1;return 0;}
static void show(void){ko_ui_invalidate();ko_draw();}
int main(void){
 int bad=0;memset(bank_flash,255,sizeof bank_flash);ui_power_on();slc_store_boot();ko.on=1;usb.config=1;usb.suspended=0;
 song.master_q12=4096;ko_setup();bus_blocks(32);
 for(int id=0;id<2;id++){
  song.sel=id*2;ko.view=33;usb_sample_reset(1);ko_usb_start();feed(500);ko_usb_stop();while(ko_usb.state==2)ko_usb_poll();keep_take();
  bad+=check("source recording saved",ko_bank_active && !ko_usb.state);
 }
 ko_setup();bus_blocks(40);go_home();ui.menu=ui.confirm=ui.layer=0;ui.home=1;usb_lint=1;
 for(int id=0;id<2;id++){
  song.sel=id*2;ko_prepare();ko.view=0;ko_table_t t={.n=4};
  for(int j=0;j<4;j++)t.chop[j]=(ko_chop_t){.a=0,.b=10000,.rsv=KO_GATE};
  bad+=check("set four chops",ko_restore(&t));ko_select(0);
  page_tap(B_ARP);page_tap(B_SCL);show();bad+=check("ARP SEL opens bus mix",ko.view==35);
  page_tap(B_ENV);show();bad+=check("ENV opens routing",ko.view==37);
  for(int j=0;j<3;j++){
   ko_select(j);ko_knob(1,id*3+j+1);show();
   bad+=check("assign chop via K2",ko_table()->chop[j].bus==id*3+j+1);
  }
  ko_select(3);ko_knob(1,6);ko_knob(1,-6);show();
  bad+=check("return to direct",ko_table()->chop[3].bus==0);
  page_tap(B_ENV);page_tap(B_FX);show();bad+=check("FX opens sends",ko.view==36);
  page_tap(B_FX);show();
 }
 ko_knob(0,-5);ko_knob(1,-1);ko_knob(2,-1);ko_knob(3,1);show();
 bad+=check("focus level pan and mute",!crow_focus && crow_strip[0].level==111 && crow_strip[0].pan==-1 && crow_mutes==1);
 ko_knob(3,-1);page_tap(B_FX);ko_knob(1,1);ko_knob(2,1);ko_knob(3,1);show();
 bad+=check("delay and chorus sends only",crow_strip[0].delay && crow_strip[0].chorus && !crow_strip[0].reverb);
 bad+=check("LCD labels fit",!usb_text_clipped);
 crow_strip_t saved=crow_strip[0];bad+=check("bus settings committed",ko_store_sector(1)==3);
 memset(crow_strip,0,sizeof crow_strip);
 for(int id=0;id<2;id++){
  song.sel=id*2;ko_edit()->chop[0].bus=0;ko_publish(0);ko_store_load();
  bad+=check("routing and bus mix reload",ko_table()->chop[0].bus==id*3+1 && !memcmp(crow_strip,&saved,sizeof saved));
 }
 for(int i=0;i<6;i++)crow_strip[i]=(crow_strip_t)CROW_UNITY;
 song.sel=0;ko.view=35;ui_input();int keys[]={0,2,4,6,7,9};
 for(int i=0;i<6;i++){
  fm1_in.notes=host_notes=1u<<keys[i];ui_input();bus_blocks(1);fm1_in.notes=0;ui_input();bus_blocks(1);
  bad+=check("live mute without triggering any voice",crow_mutes==(1u<<(i+1))-1 && !voices_busy());
 }
 crow_mutes=0;
 for(int i=0;i<6;i++)trk_note_on(trk+(i/3)*2,60+i%3,100);
 bus_blocks(10);int ok=crow_active==63;
 for(int i=0;i<6;i++)ok&=any_signal(crow_audio[i]);
 printf("Bus mask %u active voices %u\n",crow_active,voices_busy());
 bad+=check("six simultaneous real song sums",ok && voices_busy()==6);
 for(int i=0;i<6;i++){
  crow_mutes=63^(1<<i);crow_strip[i].pan=-64;bus_blocks(3);
  bad+=check("left only isolated bus",any_signal(mix_l)&&!any_signal(mix_r));
  crow_strip[i].pan=64;bus_blocks(3);
  bad+=check("right only isolated bus",!any_signal(mix_l)&&any_signal(mix_r));
  crow_strip[i].level=0;bus_blocks(3);bad+=check("zero fader silences isolated bus",!any_signal(mix_l)&&!any_signal(mix_r));
  crow_strip[i]=(crow_strip_t)CROW_UNITY;
 }
 crow_mutes=63;bus_blocks(4);
 bad+=check("all muted, six voices keep advancing",!any_signal(mix_l)&&!any_signal(mix_r)&&voices_busy()==6);
 crow_mutes=0;bus_blocks(4);bad+=check("unmute sustained notes",any_signal(mix_l)&&any_signal(mix_r));
 for(int i=0;i<3;i++)for(int j=0;j<NVOICE;j++)voice_kill(&trk[i].v[j]);
 bus_blocks(10);crow_mutes=63;trk[0].p[P_LEVEL]=112;trk_note_on(trk,63,96);bus_blocks(8);
 bad+=check("direct unaffected by six mutes",!crow_active && any_signal(mix_l));
 for(int i=0;i<NVOICE;i++)voice_kill(&trk[0].v[i]);
 song.sel=2;ko.view=37;ko_select(0);ko_knob(1,-3);
 bad+=check("second song also routes to bus 1",ko_table()->chop[0].bus==1);
 crow_mutes=0;trk_note_on(trk,60,100);trk_note_on(trk+2,60,100);bus_blocks(5);
 bad+=check("two sources share one live bus",voices_busy()==2 && crow_active==1 && any_signal(mix_l));
 int shared=1;
 for(int i=0;i<CTL;i++)shared &= (crow_audio[0][i]%2)==0;
 bad+=check("identical takes sum on the same bus",shared && any_signal(crow_audio[0]));
 trk[0].p[P_MUTE]=1;bus_blocks(4);
 bad+=check("source mute isolates only its contribution",any_signal(mix_l) && crow_active==1);
 trk[2].p[P_MUTE]=1;bus_blocks(4);bad+=check("both source mutes silence bus",!crow_active && !any_signal(mix_l));
 trk[0].p[P_MUTE]=trk[2].p[P_MUTE]=0;
 page_tap(B_ENV);page_tap(B_SEQ);bad+=check("sequencer accessible from bus mixer",ko.view==7);
 for(int i=0;i<CTL;i++)crow_audio[0][i]=4000;
 crow_active=1;crow_strip[0]=(crow_strip_t){112,0,32,64,96};crow_mutes=0;
 for(int k=0;k<2;k++){
  for(int i=0;i<CTL;i++)mix_l[i]=mix_r[i]=send_d[i]=send_c[i]=send_r[i]=0;
  crow_mix(CTL);
 }
 bad+=check("exact independent post-fader sends",mix_l[0]==4000 && mix_r[0]==4000 && send_d[0]==1000 && send_c[0]==2000 && send_r[0]==3000);
 printf("Bus test errors %d\n",bad);return bad!=0;
}
