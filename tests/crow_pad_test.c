/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_RECLAIM_MAIN original_reclaim_main
#include "ko_reclaim_test.c"
#undef KO_RECLAIM_MAIN
static uint32_t pad_crc(unsigned i){
 return ko_bank_crc(ko_bank.kit_off+ko_bank.zone[i].off,(ko_bank.zone[i].n+1u)/2);
}
#ifndef CROW_PAD_MAIN
#define CROW_PAD_MAIN main
#endif
int CROW_PAD_MAIN(void){
 if(original_reclaim_main())return 1;
 int bad=0;usb_lint=0;ko_usb_discard();ui.msg_t=0;ui.confirm=0;ui.home=1;ui.menu=0;
 for(int id=1;id>=0;id--){
  song.sel=2*id;ko_prepare();ko.view=20;
  uint32_t first=ko_bank_song_crc,second=ko_bank_second_crc,kit=ko_bank_kit_crc,old[16];
  for(int i=0;i<16;i++)old[i]=pad_crc(i);
  ko_table_t t={.n=4,.chop={{.a=113,.b=1114,.pitch=-7,.gain=42,.reverse=1,.rsv=KO_LATCH},
     {.a=0,.b=64,.pad=1},{.a=310,.b=1320},{.a=201,.b=1696,.cents=20}}};
  ko_restore(&t);ko.dirty=1;ko_select(0);ko_kit_params[1].level=77;
  ko_kit_params[14]=(ko_pad_params_t){.pitch=4,.choke=2,.decay=2,.level=33};
  ko_seq[1].cursor=6;ko_quantize[1]=1;
  page_tap(B_SCL);ko_knob(1,2);ko_knob(3,16);ko_keep_mask[id]=11;
  bad+=check("drum destination and pad 16",ko.view==34 && ko_keep_target==2 && crow_first_pad==15);
  uint32_t before=erases;
  bad+=check("reject overflow without writing",!ko_keep_apply() && erases==before && ko_bank_kit_crc==kit);
  ko_knob(3,-1);page_tap(B_SCL);usb_lint=1;ko_ui_invalidate();ko_draw();usb_lint=0;page_tap(B_LFO);
  bad+=check("cancel before overwrite",ko.view==34 && !ko_keep_confirm && erases==before && !usb_text_clipped);
  page_tap(B_SCL);page_tap(B_SCL);
  bad+=check("copy opens first destination pad",song.sel==1 && ko.view==16 && ko_kit_pad==14 && !ko_usb.state);
  bad+=check("two independent one shots in mark order",ko_bank.zone[14].n==1001 && ko_bank.zone[15].n==1495 && !ko_bank.zone[14].looped && !ko_bank.zone[15].looped && ko_bank.zone[14].rate==32768 && ko_bank.zone[15].rate==32768);
  int ok=1;for(int i=0;i<14;i++)ok&=pad_crc(i)==old[i];
  bad+=check("other pads and songs retained",ok && first==ko_bank_song_crc && second==ko_bank_second_crc && ko_bank_active);
  bad+=check("standard pad defaults",ko_kit_params[1].level==77 && ko_kit_params[14].level==127 && !ko_kit_params[14].pitch && !ko_kit_params[14].choke && !ko_kit_params[14].decay);
  bad+=check("preserve kit sequencer and quantize",ko_seq[1].cursor==6 && ko_quantize[1]==1);
  uint32_t saved=pad_crc(14);ko_bank_scan();ko_prepare();song.sel=2*id;
  bad+=check("copied kit survives deleting original chop and reclaim",crow_edit(0,0) && ko_bank_active && saved==pad_crc(14));
 }
 uint8_t *data;uint32_t len;
 if(load("build/ko-fixtures/dual.kob",&data,&len))return 2;
 song.sel=0;ko_usb_discard();ko_setup();pump(40);
 if(upload(data,len))return 3;
 free(data);ko_bank_scan();smp_user_gen++;ko_prepare();
 /* Old full kit needs more temporary space than remains in this bank. */
 song.sel=0;ko_table_t too_big={.n=1,.chop={{.a=500,.b=3000}}};ko_restore(&too_big);ko_keep_target=2;ko_keep_mask[0]=1;crow_first_pad=0;
 uint32_t prior=ko_bank_kit_crc;bad+=check("near-full kit refuses without damage",!ko_keep_apply() && ko_bank_active && prior==ko_bank_kit_crc);
 ko_usb_discard();pump(40);if(load("build/ko-fixtures/dual-edit.kob",&data,&len)||upload(data,len))return 4;
 free(data);ko_bank_scan();smp_user_gen++;ko_prepare();
 for(int id=0;id<2;id++){
  song.sel=id*2;ko_table_t t={.n=1,.chop={{.a=500,.b=3000}}};ko_restore(&t);
  ko_keep_target=2;ko_keep_mask[id]=1;crow_first_pad=id;
  if(!id){
   uint32_t crc=ko_bank_kit_crc;fail_write=1;
   bad+=check("failed pad write leaves original kit live",!ko_keep_apply() && ko_bank_active && crc==ko_bank_kit_crc && !ko_usb.state);
   fail_write=0;ko_bank_scan();ko_prepare();
  }
  printf("Loaded song %d codec %u rate %u used %u\n",id+1,id?ko_bank_second.codec:ko_bank.codec,id?ko_bank_second.rate:ko_bank.rate,ko_bank.used);
  bad+=check("loader bank chop to kit",ko_keep_apply() && ko_bank_active && ko_bank.zone[id].n==ko_keep_scale(2500,id?ko_bank_second.rate:ko_bank.rate));
  track_t *kit=&trk[1];kit->p[P_LEVEL]=100; song.master_q12=4096;
  int32_t audio[CTL*2];int peak=0,live=0;
  trk_note_on(kit,60+id,114);mix_block(audio,CTL);trk_note_off(kit,60+id);
  for(int b=0;b<220;b++){
   mix_block(audio,CTL);
   if(b>12 && b<110)for(int k=0;k<CTL*2;k++)if(abs(audio[k])>peak)peak=abs(audio[k]);
  }
  for(int k=0;k<NVOICE;k++)live+=kit->v[k].active;
  bad+=check("copied MP3 hit sounds after note off then ends",peak>0 && live==0);
 }
 song.sel=2;ko_prepare();ko_table_t full={.n=16};
 for(int i=0;i<16;i++)full.chop[i]=(ko_chop_t){.a=211*i,.b=211*i+401+i};
 ko_restore(&full);ko_keep_mask[1]=~0u;ko_keep_target=2;crow_first_pad=0;
 int complete=ko_keep_apply() && ko_bank_active && ko_bank.kit_n==16;
 for(int i=0;i<16;i++)complete&=ko_bank.zone[i].n==401+i && !ko_bank.zone[i].looped;
 bad+=check("16 MP3 chops copied in one operation",complete);
 song.sel=0;ko_prepare();uint32_t kit_crc=ko_bank_kit_crc;
 full.n=1;full.chop[0].a=0;full.chop[0].b=ko_bank.samples;ko_restore(&full);ko_keep_mask[0]=1;
 bad+=check("oversized hit refused with live kit intact",!ko_keep_apply() && !ko_usb.state && ko_bank_active && ko_bank_kit_crc==kit_crc);
 song.sel=1;ko.view=16;ko_kit_pad=4;ui.home=1;ui.menu=ui.confirm=0;
 uint32_t oldused=ko_bank.used,first=ko_bank_song_crc,second=ko_bank_second_crc,other=pad_crc(5),minus=1u<<panel.btn[B_OCTDN];
 for(int yes=0;yes<2;yes++){
  fm1_in.buttons=host_pressed=minus;ui_input();host_ticks+=1000001u*FM1_TICKS_PER_US;ui_input();
  usb_lint=1;ko_ui_invalidate();ko_draw();usb_lint=0;
  bad+=check("hold opens numbered pad prompt without deleting",crow_delete && crow_slot==4 && !usb_text_clipped && ko_bank_kit_crc==kit_crc);
  fm1_in.buttons=0;ui_input();fm1_in.buttons=host_pressed=1u<<panel.btn[yes?B_OCTDN:B_OCTUP];ui_input();fm1_in.buttons=0;ui_input();
  if(!yes)bad+=check("cancel preserves entire kit",!crow_delete && ko_bank_kit_crc==kit_crc);
 }
 ko_bank_scan();ko_prepare();
 bad+=check("pad delete survives rescan and reclaims space",ko_bank_active && ko_bank.zone[4].n==2 && ko_bank.used<oldused && ko_bank.kit_n==16);
 bad+=check("unaffected songs and adjacent pad intact",ko_bank_song_crc==first && ko_bank_second_crc==second && pad_crc(5)==other);
 bad+=check("empty pad cannot be deleted twice",!crow_remove_pad(4));
 fail_write=1;bad+=check("failed delete keeps pad",!crow_remove_pad(5) && pad_crc(5)==other && !ko_usb.state);fail_write=0;
 int ok=1;for(int i=15;i>=0;i--)if(i!=4)ok&=crow_remove_pad(i);
 ko_bank_scan();ko_prepare();
 bad+=check("delete final pad without emptying songs",ok && ko_bank_active && !ko_bank.kit_n && !ko_bank.kit_len && !usr_nz[1] && ko_bank_song_crc==first && ko_bank_second_crc==second);
 song.sel=2;ko_prepare();ko_keep_mask[1]=1;ko_keep_target=2;crow_first_pad=5;
 bad+=check("refill an empty kit",ko_keep_apply() && ko_bank.kit_n==6 && ko_bank.zone[5].n==401);
 printf("Crow pad errors %d\n",bad);return !!bad;
}
