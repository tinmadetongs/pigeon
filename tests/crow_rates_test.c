/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_RECLAIM_MAIN rates_base
#include "ko_reclaim_test.c"
static void record_rate(unsigned r){
 ko_usb_discard();ko.view=33;ko_usb_option(3,(int)ko_rec_options.rate-(int)r);
 usb_sample_reset(1);ko_usb_start();feed(400);ko_usb_stop();while(ko_usb.state==2)ko_usb_poll();
}
int main(void){
 int bad=0;memset(bank_flash,255,sizeof bank_flash);ui_power_on();slc_store_boot();ko.on=1;usb.config=1;usb.suspended=0;song.sel=0;
 for(int r=0;r<3;r++){
  ko_usb_option(3,(int)ko_rec_options.rate-r);
  bad+=check("available seconds",ko_usb_remaining()==(r==0?43:r==1?57:86));
  record_rate(r);bad+=check("capture sample count",ko_usb.state==4 && ko_usb.samples==2300*(4-r) && ko_usb.written==1150*(4-r));
  ko_usb_audition();int frames=0;while(ko_usb.preview && frames<24000){mix_l[0]=mix_r[0]=0;ko_usb_audio(1);frames++;}
  bad+=check("audition duration",frames==18401);
  ko_usb_discard();
 }
 /* Stress the complete pool and the odd-frame stop path. No sample
    erase may touch the pattern sectors allocated in 0.5.0. */
 for(unsigned i=0;i<8;i++)memset(bank_flash+ko_usb_phys(CROW_LIMIT+i*4096),0x5a,4096);
 for(unsigned r=1;r<=2;r++){
  ko_usb_discard();ko_usb_option(3,(int)ko_rec_options.rate-r);
  usb_sample_reset(1);ko_usb_start();feed(90000);
  while(ko_usb.state==2)ko_usb_poll();
  bad+=check("full lower-rate take stops at capacity",ko_usb.state==4 && ko_usb.samples==(468u*1024-1024)*2 && !ko_usb.error);
  int safe=1;for(unsigned i=0;i<8;i++)for(unsigned j=0;j<4096;j++)safe&=bank_flash[ko_usb_phys(CROW_LIMIT+i*4096)+j]==0x5a;
  bad+=check("upper pattern sectors preserved",safe);
  ko_usb_discard();ko_usb_option(1,1);usb_sample_reset(1);ko_usb_start();feed(1000);
  bad+=check("one second recording limit",ko_usb.state==4 && ko_usb.samples==crow_hz[r] && ko_usb.written==(crow_hz[r]+1)/2);
  ko_usb_discard();ko_usb_option(1,-1);
  memset(&cr_filter,0,sizeof cr_filter);int peak=0;
  for(int j=0;j<1024;j++){int32_t v=j%2?30000:-30000;if(cr_convert(&v)&&j>96&&abs(v)>peak)peak=abs(v);}
  bad+=check("out-of-band Nyquist attenuation",peak<100);
 }
 record_rate(2);ko_usb.single=1;keep_take();
 bad+=check("whole 11k take",ko_bank.rate==11025 && ko_bank.samples==4600 && ko_table()->n==1);
 record_rate(1);ko_usb.state=CROW_PICK;
 bad+=check("16k insert",crow_edit(1,1));
 bad+=check("mixed ranges native length",ko_table()->n==2 && ko_table()->chop[0].rate_id==2 && ko_table()->chop[1].rate_id==1 && ko_bank.samples==64+4600+6900);
 record_rate(0);ko_usb.state=CROW_PICK;
 bad+=check("stock insert",crow_edit(1,2) && ko_table()->chop[2].rate_id==0 && ko_bank.samples==64+4600+6900+9200);
 ko_select(1);bad+=check("mixed join refused",!ko_join());ko.cursor=ko_table()->chop[1].a+500;
 bad+=check("split and duplicate inherit",ko_split() && ko_duplicate() && ko_table()->chop[2].rate_id==1 && ko_table()->chop[3].rate_id==1);
 ko_store_sector(1);ko_states[0].loaded=0;ko_bank_scan();smp_user_gen++;ko_prepare();
 bad+=check("mixed rates persist",ko_table()->chop[0].rate_id==2 && ko_table()->chop[3].rate_id==1);
 ko_keep_target=2;ko_keep_mask[0]=31;crow_first_pad=0;
 bad+=check("mixed pad copy",ko_keep_apply() && ko_bank.kit_n==5 && ko_bank.zone[0].rate==16384 && ko_bank.zone[1].rate==24576 && ko_bank.zone[4].rate==32768);
 song.sel=0;ko_prepare();ko_keep_target=1;ko_keep_mask[0]=31;
 bad+=check("mixed song copy",ko_keep_apply());song.sel=2;ko_prepare();
 bad+=check("song 2 retains rates and deduplicates",ko_table()->chop[0].rate_id==2 && ko_table()->chop[2].rate_id==1 && ko_bank_second.samples==64+4600+6900+9200);
 song.sel=1;ko_kit_pad=5;record_rate(1);keep_take();
 bad+=check("direct drum take",ko_bank.zone[5].rate==24576 && ko_bank.zone[5].n==6900);
 printf("Rate errors %d\n",bad);return !!bad;
}
