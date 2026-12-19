/* SPDX-License-Identifier: GPL-3.0-only */
/* One whole saved A-D pattern per step. Only the audio thread advances
 * the running list. Flash reads and writes stay on the main thread. */
#define CS_MAX 254u
static struct {
    uint8_t data[CS_MAX],clock[8],slot,seed,loaded,confirm,start;
    volatile uint8_t len,pos,compose,active,next,dirty;
} cs;
static int (*cs_io)(int save);
static void cs_step(uint32_t step,uint8_t pick){
    if(step==cs.len && step<CS_MAX){
        cs.data[step]=pick;
        cs.dirty=1;
        RING_PUBLISH();cs.len=step+1u;
    }
    for(uint32_t k=0;k<NTRK;k++)chain.config.row[0].slot[k]=cs.data[step];
    chain.config.row[0].repeat=1;
    cs.pos=step;
}
