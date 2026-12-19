/* SPDX-License-Identifier: GPL-3.0-only */
#define CROW_STOCK_TEST 1
#include "pigeon_recovery_test.c"
#undef main
int main(int argc,char **argv){
 if(argc!=3)return 2;
 size_t len;
 uint8_t *old=load_logical(argv[1],&len);
 logical=load_logical(argv[2],&logical_len);
 uint32_t of=flash_off(old),nf=flash_off(logical);
 static uint8_t base[sizeof nor];
 if(of!=1024 || len<of+0xa9000 || nf!=1024 || logical_len<nf+0x93000)return 2;
 memset(base,255,sizeof base);memcpy(base,old+of,0xa9000);
 memcpy(nor,base,sizeof nor);if(ldr_chip_key(&chip_key))return 3;
 int bad=exercise(base,nf,0);
 bad+=check("V16 board header unchanged",!memcmp(base,nor,0x4000));
 bad+=check("complete CROW code loaded",!memcmp(nor+0x4000,logical+nf+0x4000,KO_GROW_LO-0x4000));
 bad+=check("app tail and commit match",!memcmp(nor+KO_APP_DATA_HI,logical+nf+KO_APP_DATA_HI,0x93000-KO_APP_DATA_HI));
 bad+=check("repeat installation causes no erases",(erases=0,ldr_session()==0 && !erases));
 return bad!=0;
}
