/* SPDX-License-Identifier: GPL-3.0-only */
#define CROW_PAD_MAIN crow_pad_base
#include "crow_pad_test.c"
#undef main
int main(void){
 if(crow_pad_base())return 1;
 int bad=0;song.sel=1;ko_kit_pad=5;ko.view=16;
 page_tap(B_EDIT);
 bad+=check("pad editor opens",ko.view==28);
 cr_wave(0,5);cr_wave(1,-10);cr_wave(-1,0);
 unsigned a=cuts[5].a,b=cuts[5].b;
 bad+=check("trim bounds",a>0 && b<401 && b>a);
 ko_store_sector(1);ko_kit_defaults();ko_context=0;ko_store_load();
 bad+=check("trim recall",cuts[5].a==a && cuts[5].b==b);
 uint32_t first=ko_bank_song_crc,kit=ko_bank_kit_crc;
 song.sel=2;ko_prepare();
 bad+=check("clear 2",crow_edit(0,KO_CHOPS) && ko_bank_active && ko_bank_song_crc==first && ko_bank_kit_crc==kit && !crow_occupied(0));
 song.sel=0;ko_prepare();
 bad+=check("clear 1",crow_edit(0,KO_CHOPS) && ko_bank_active && ko_bank_kit_crc==kit && !crow_occupied(0));
 song.sel=1;ko_prepare();ko.view=16;
 for(int yes=0;yes<=1;yes++){
  fm1_in.buttons=host_pressed=1u<<panel.btn[B_OCTDN];ui_input();host_ticks+=1000001u*FM1_TICKS_PER_US;ui_input();
  fm1_in.buttons=0;ui_input();fm1_in.buttons=host_pressed=1u<<panel.btn[B_SCL];ui_input();fm1_in.buttons=0;ui_input();
  bad+=check("second clear prompt",crow_delete==2 && ko_bank_kit_crc==kit);
  fm1_in.buttons=host_pressed=1u<<panel.btn[yes?B_OCTUP:B_OCTDN];ui_input();fm1_in.buttons=0;ui_input();
  if(!yes)bad+=check("cancel kit clear",!crow_delete && ko_bank_kit_crc==kit);
 }
 bad+=check("clear kit", ko_bank_active && !ko_bank.kit_n && !cuts[5].a);
 return !!bad;
}
