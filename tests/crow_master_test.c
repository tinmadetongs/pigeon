/* SPDX-License-Identifier: GPL-3.0-only */
#define KO_TEST_MAIN old_ko_test
#include "ko_test.c"
int main(void){
 int bad=0,prev=0;
 for(int k=0;k<=1023;k++){
   dc_l=dc_r=dce_l=dce_r=0;lim_env=LIM_T;
   int l=12*master_of_pot(k),r=-l/2;
   master_out(&l,&r);
   if(l<prev || abs(l-6*(int)master_of_pot(k))>8 || abs(r+l/2)>2)bad++;
   prev=l;
   if(k==680 || k==800 || k==1023)printf("ADC %d output %d\n",k,l);
 }
 printf("Nonlinear or nonmonotonic positions %d of 1024\n",bad);
 for(int i=0;i<100000;i++){
   int l=(i%2?-1:1)*(i*13),r=-l/2;
   master_out(&l,&r);
   if(abs(l)>32767 || abs(r)>32767) return 2;
 }
 song.master_q12=2048;int32_t pair[]={20000,-20000};usb_fixed_dac(pair,1);
 if(pair[0]!=10000 || pair[1]!=-10000)return 3;
 puts("Overload bounds and fixed USB monitor scaling passed");
 return !!bad;
}
