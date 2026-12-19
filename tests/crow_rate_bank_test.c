/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_RECLAIM_MAIN base_bank_test
#include "ko_reclaim_test.c"
int main(void){
 int bad=0;memset(bank_flash,255,sizeof bank_flash);ui_power_on();slc_store_boot();ko.on=1;song.sel=0;song.master_q12=4096;ko_setup();pump(32);
 uint8_t *data;uint32_t n;
 if(load("build/ko-fixtures/rates.kob",&data,&n))return 2;
 uint8_t q=7;
 bad+=check("rate capability",request(98,&q,1)==75 && ed_out[6]==7 && ed_out[7]==63);
 bad+=check("loader bank upload",!upload(data,n-4096));
 for(unsigned i=0;i<4096;i+=256){
   uint8_t a[300];wire21(a,i);
   if(request(95,a,3+packed(a+3,data+n-4096+i,256)))return 3;
 }
 free(data);ko_bank_scan();smp_user_gen++;ko_prepare();
 bad+=check("loader mixed song metadata",ko_table()->n==32 && ko_table()->chop[0].rate_id==2 && ko_table()->chop[0].bus==6 && ko_table()->chop[1].rate_id==1 && !ko_table()->chop[2].rate_id && ko_table()->chop[3].rate_id==5);
 bad+=check("loader drum ratios",ko_bank.zone[0].rate==16384 && ko_bank.zone[1].rate==24576 && ko_bank.zone[2].rate==32768 && ko_bank.zone[3].rate==49152);
 for(int i=0;i<4;i++){
  track_t *t=&trk[0];trk_all_off(t);pump(100);trk_note_on(t,60+i,100);pump(32);
  int ok=0;
  for(int v=0;v<NVOICE;v++)if(t->v[v].active && t->v[v].note==60+i){
   int advance=t->v[v].ph[0]-ko_table()->chop[i].a;
   printf("chop %d advanced %d frames in 1024 output frames\n",i+1,advance);
   ok=abs(advance-128*(i==3?6:i+2))<=1;
  }
  bad+=check("native voice speed",ok);
 }
 return !!bad;
}
