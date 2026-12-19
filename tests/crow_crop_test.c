/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_RECLAIM_MAIN base_high_test
#include "ko_reclaim_test.c"
static void capture_ms(unsigned ms){
 usb_sample_reset(1);ko_usb_start();
 for(unsigned t=0;t<ms && ko_usb.state==1;t++){
  uint8_t packet[90]={0};unsigned n=44+(t%10==9);
  for(unsigned i=0;i<n;i++)packet[2*i+1]=(uint8_t)((i%8)*17-60);
  usb_sample_take(packet,n*2);ko_usb_poll();
 }
 if(ko_usb.state==1)ko_usb_stop();
 while(ko_usb.state==2)ko_usb_poll();
}
int main(void){
 int bad=0;memset(bank_flash,255,sizeof bank_flash);ui_power_on();slc_store_boot();ko.on=1;usb.config=1;usb.suspended=0;song.sel=0;ko_setup();pump(32);
 ko_usb_option(3,1);
 bad+=check("33.075 selection and 28 s available",CR_HZ==33075 && ko_usb_remaining()==28);
 capture_ms(1000);
 bad+=check("44100 input to 33075 native frames",ko_usb.state==4 && ko_usb.samples==33075 && ko_usb.written==16538);
 ko_usb_audition();int frames=0;while(ko_usb.preview && frames<50000){mix_l[0]=mix_r[0]=0;ko_usb_audio(1);frames++;}
 bad+=check("exact 1 second monitor",frames==44101);
 ko_usb.single=1;keep_take();
 bad+=check("high-rate whole take",ko_bank.rate==33075 && ko_bank.samples==33075 && slc_get(1)->rate==49152);
 ko_usb_option(3,-3);capture_ms(1000);ko_usb.state=CROW_PICK;
 bad+=check("11k addition to 33k song",crow_edit(1,1) && ko_table()->chop[0].rate_id==5 && ko_table()->chop[1].rate_id==2);
 ko_usb_option(3,3);capture_ms(1000);ko_usb.state=CROW_PICK;
 bad+=check("high-rate slot insert",crow_edit(1,2) && ko_table()->chop[2].rate_id==5);
 ko_store_sector(1);ko_states[0].loaded=0;ko_bank_scan();smp_user_gen++;ko_prepare();
 bad+=check("rate 5 survives reload",ko_table()->chop[0].rate_id==5 && ko_table()->chop[2].rate_id==5);
 ko_keep_target=2;ko_keep_mask[0]=7;crow_first_pad=0;
 bad+=check("mixed drum kit",ko_keep_apply() && ko_bank.zone[0].rate==49152 && ko_bank.zone[1].rate==16384 && ko_bank.zone[2].rate==49152);
 song.sel=1;ko_kit_pad=0;ko.view=16;ui.home=1;ui.menu=ui.confirm=0;
 page_tap(B_EDIT);ko_kit_params[0].pitch=3;ko_kit_params[0].level=81;
 cr_seek(0,3001,10002);cr_seek(1,25,5000);ko_store_sector(1);
 unsigned other=ko_bank_crc(ko_bank.kit_off+ko_bank.zone[1].off,(ko_bank.zone[1].n+1)/2);
 unsigned songcrc=ko_bank_song_crc,kit=ko_bank_kit_crc,before=ko_bank.kit_len;
 fail_write=1;bad+=check("write failure keeps original",!crow_pad_edit(0,1) && ko_bank_kit_crc==kit && cuts[0].a==3001);fail_write=0;
 ko.view=28;
 for(int yes=0;yes<2;yes++){
  fm1_in.buttons=host_pressed=1u<<panel.btn[B_OCTDN];ui_input();host_ticks+=1000001u*FM1_TICKS_PER_US;ui_input();
  fm1_in.buttons=0;ui_input();
  bad+=check("confirm crop before erase",crow_delete && ko_bank_kit_crc==kit && ko.view==28);
  fm1_in.buttons=host_pressed=1u<<panel.btn[yes?B_OCTDN:B_OCTUP];ui_input();fm1_in.buttons=0;ui_input();
  if(!yes)bad+=check("cancel",!crow_delete && ko_bank_kit_crc==kit);
 }
 printf("kit bytes %u -> %u\n",before,ko_bank.kit_len);
 bad+=check("space reclaimed",before==ko_bank.kit_len+13037 && ko_bank.zone[0].n==7001 && ko_bank.zone[0].rate==49152);
 ko_store_sector(1);ko_states[0].loaded=0;ko_bank_scan();smp_user_gen++;ko_prepare();
 bad+=check("persist pad controls and other trims",ko_kit_params[0].pitch==3 && ko_kit_params[0].level==81 && !cuts[0].a && !cuts[0].b && cuts[1].a==25);
 bad+=check("unaffected audio intact",ko_bank_song_crc==songcrc && other==ko_bank_crc(ko_bank.kit_off+ko_bank.zone[1].off,(ko_bank.zone[1].n+1)/2));
 bad+=check("unchanged pad refused",!crow_pad_edit(0,1));
 unsigned prefix=ko_bank_crc(ko_bank.kit_off+ko_bank.zone[0].off,788);cr_seek(0,0,1576);
 bad+=check("tail-only crop retains exact encoded prefix",crow_pad_edit(0,1) && ko_bank.zone[0].n==1576 && ko_bank_crc(ko_bank.kit_off+ko_bank.zone[0].off,788)==prefix);
 ko_kit_pad=3;capture_ms(1000);keep_take();
 bad+=check("USB pad 4 recorded at 33.075",ko_bank.zone[3].rate==49152 && ko_bank.zone[3].n==33075);
 cr_seek(3,105,4200);
 bad+=check("USB pad 4 crop",crow_pad_edit(3,1) && ko_bank.zone[3].n==4095 && ko_bank.zone[3].rate==49152);
 /* Model a loader kit with two pointers to the same encoded hit. */
 ko_bank_hdr_t saved=ko_bank;
 ko_bank.kit_len-=(ko_bank.zone[3].n+1)/2;ko_bank.zone[3]=ko_bank.zone[0];
 cr_seek(0,10,500);uint32_t writes=erases;
 bad+=check("shared hit refuses expansion without erase",!crow_pad_edit(0,1) && erases==writes);
 ko_bank=saved;
 song.sel=0;ko_prepare();capture_ms(30000);
 bad+=check("full 33k capture bounded",ko_usb.state==4 && ko_usb.samples==ko_usb.capacity*2 && !ko_usb.error);
 /* Measure filter response before the ADPCM encoder. */
 for(int test=0;test<2;test++){
   memset(&cr_filter,0,sizeof cr_filter);double sum=0;int n=0;
   for(int i=0;i<44100;i++){int32_t v=12000*sin(6.283185307179586*i*(test?20000:12500)/44100.);
    if(cr_convert(&v)&&i>=96){sum+=(double)v*v;n++;}}
   double gain=sqrt(sum*2/n)/12000;
   printf("%s gain %.5f\n",test?"20k":"12.5k",gain);
   bad+=check("high-band response",test?gain<.02:gain>.85);
 }
 return !!bad;
}
