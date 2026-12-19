/* SPDX-License-Identifier: GPL-3.0-only */
#include <string.h>
#define KO_TEST_MAIN original_ko_main
#include "ko_test.c"
int main(void){
 ui_power_on();memset(ko_flash,255,sizeof ko_flash);slc_store_boot();
 fixture(0,0);fixture(1,1);fixture(2,0);ko.on=1;ko_setup();render_blocks(40);
 song.g[G_ROUTE]=ROUTE_TRACK;song.master_q12=4096;
 int bad=0;int32_t audio[2*CTL];
 for(int track=0;track<=2;track+=2){
  song.sel=track;menu_put(MI_TCH1,track?9:5);menu_put(MI_TCH2,1);menu_put(MI_TCH3,track?5:9);
  ko_prepare();track_t *t=&trk[track];t->p[P_LEVEL]=100;
  ko_table_t table={.n=1,.chop={{.a=0,.b=16000,.rsv=KO_GATE}}};ko_restore(&table);render_blocks(50);
  for(int mode=0;mode<4;mode++){
   crow_cycle();int w=crow_keys(),errors=0,minimum=999999;
   for(int j=0;j<128;j++){
    midi_in_event(9u|(0x95u<<8)|(j<<16)|(96u<<24));
    int peak=0,held=0,blocks=j==60?400:12;
    for(int b=0;b<blocks;b++){
     mix_block(audio,CTL);
     if(b>=blocks/2)for(int k=0;k<2*CTL;k++)if(abs(audio[k])>peak)peak=abs(audio[k]);
    }
    if(peak<minimum)minimum=peak;
    for(int i=0;i<NVOICE;i++)if(t->v[i].active&&t->v[i].gate&&t->v[i].note==j&&ko_voice_transpose[track/2][i]==t->p[P_TRANS]+(w?j%w:0))held=1;
    if(!held||!peak||midi_note_get(5,j)!=track+1)errors++;
    midi_in_event((j&1?9u|(0x95u<<8):8u|(0x85u<<8))|(j<<16));render_blocks(2);
    if(midi_note_get(5,j))errors++;
    for(int i=0;i<NVOICE;i++)voice_kill(&t->v[i]);
   }
   printf("Song %d width %d minimum peak %d errors %d\n",track/2+1,w,minimum,errors);bad+=errors;
  }
  table.n=3;table.chop[1]=table.chop[2]=table.chop[0];table.chop[1].pad=1;ko_restore(&table);
  for(int w=6;w<=12;w=w==6?8:w+4){
   crow_cycle();bad+=crow_keys()!=w;
   for(int n=0;n<128;n++){
    int slot=n/w%3,found=0;
    midi_note_event(5,n,127);
    for(int i=0;i<NVOICE;i++){
     voice_t *v=&t->v[i];
     if(v->active && v->note==n && ((v->s[4]>>8)&63)==slot)found=1;
     voice_kill(v);
    }
    bad+=found!=(slot!=1) || midi_note_get(5,n)!=(slot==1?0:track+1);
    midi_note_event(5,n,0);render_blocks(3);
   }
  }
  crow_cycle();bad+=crow_keys()!=0;
 }
 printf("Multi-chop routing and gaps checked on both songs at all widths. Total errors %d\n",bad);
 return bad!=0;
}
