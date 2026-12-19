/* SPDX-License-Identifier: GPL-3.0-only */
/* 32-tap Hann-windowed sinc at .85 of destination Nyquist. Q14.
 * The 3:4 path selects a fractional delay from the residual input phase.
 * State survives USB packet boundaries and resets once per take. */
static const int16_t cr_fir[4][32]={
{0,2,-11,-31,24,116,21,-244,-203,341,596,-254,-1309,-381,3085,6441,6439,3085,-381,-1309,-254,596,341,-203,-244,21,116,24,-31,-11,2,0},
{0,-3,15,-4,-61,96,31,-252,232,219,-683,374,870,-1871,465,8761,8767,465,-1871,870,374,-683,219,232,-252,31,96,-61,-4,15,-3,0},
{0,-4,8,20,-68,33,130,-230,7,430,-498,-220,1179,-987,-1407,6219,10236,3152,-2103,85,891,-580,-113,374,-164,-88,121,-27,-27,15,0,0},
{0,-3,-1,34,-46,-40,168,-114,-203,447,-131,-652,975,91,-2200,3229,10269,6113,-1354,-930,1084,-197,-434,362,6,-177,94,22,-39,9,2,0}};
/* High rate uses 3/4 directly. Lower rates use 1/2 followed by
 * bypass, 3/4 or 1/2. Each stage owns its own history and phase. */
typedef struct {int16_t ring[32];uint8_t head,phase;} cr_stage_t;
static cr_stage_t cr_filter[2] __attribute__((section(".pool")));
static __attribute__((noinline)) int cr_stage(cr_stage_t *s,int32_t *sample,unsigned numerator){
 s->head=(s->head-1u)&31u;
 s->ring[s->head]=(int16_t)*sample;
 s->phase+=numerator;
 if(s->phase<4)return 0;
 s->phase-=4;
 const int16_t *f=cr_fir[numerator==2?0:1+s->phase];
 int32_t v=8192;
 for(unsigned j=0;j<32;j++)v+=f[j]*s->ring[(j+s->head)&31];
 *sample=clamp(v>>14,-32768,32767);return 1;
}
static int cr_convert(int32_t *sample){
 if(ko_rec_options.rate==5)return cr_stage(cr_filter,sample,3);
 if(!cr_stage(cr_filter,sample,2))return 0;
 return !ko_rec_options.rate || cr_stage(cr_filter+1,sample,CR_FACTOR);
}
static uint32_t cr_requested(void){
 return ko_rec_options.bars?((uint32_t)ko_rec_options.bars*1323000u*CR_FACTOR)/(uint32_t)(song.g[G_BPM]>0?song.g[G_BPM]:120):(uint32_t)ko_rec_options.seconds*11025u*CR_FACTOR/2u;
}
