/* SPDX-License-Identifier: GPL-3.0-only */
/* An optional record at +256 in USR1's reserved last sector. SLM1 at +0 stays readable.
 * One copy, as SLM1: a torn write loses edits, never sample audio. Decoder states are rebuilt.
 * Slot CRCs bind each compressor to its audio; projects continue using FUNA unchanged. */
/* Keep the v0.4 disk tables byte-for-byte compatible. Decoder checkpoints are
 * derived; playback fractions live in a CRC/audio-bound extension. */
typedef struct {uint32_t a,b,st;int16_t pitch;uint16_t rsv;} ko_disk_chop_t;
typedef struct {uint32_t n;ko_disk_chop_t chop[KO_CHOPS];} ko_disk_table_t;
static void ko_disk_encode(ko_disk_table_t *out,const ko_table_t *in) {
    memset(out,0,sizeof *out);out->n=in->n;
    for(uint32_t j=0;j<KO_CHOPS;j++){const ko_chop_t *c=&in->chop[j];out->chop[j]=(ko_disk_chop_t){c->a,c->b,(uint32_t)(uint8_t)c->cents|((uint32_t)c->gain<<8)|((uint32_t)c->xfade<<20)|((uint32_t)(c->pad&1u)<<24)|((uint32_t)c->bus<<25)|((uint32_t)c->rate_id<<28),c->pitch,c->rsv};}
}
static void ko_disk_decode(ko_table_t *out,const ko_disk_table_t *in) {
    memset(out,0,sizeof *out);out->n=in->n;
    for(uint32_t j=0;j<KO_CHOPS;j++){const ko_disk_chop_t *c=&in->chop[j];out->chop[j]=(ko_chop_t){.a=c->a,.b=c->b,.st=c->st,.pitch=c->pitch,.rsv=c->rsv,.cents=(int8_t)c->st,.gain=(c->st>>8)&4095u,.xfade=(c->st>>20)&15u,.pad=(c->st>>24)&1u,.bus=((c->st>>25)&7)<=6?(c->st>>25)&7:0,.rate_id=(c->st>>28)<6?c->st>>28:0};}
}
#define KO_PLAY_REC_OFF 3648u
#define KO_PLAY_MAGIC 0x3254504bu /* KPT2 */
typedef struct {uint32_t magic,song_crc[2];uint16_t point[2][2][KO_CHOPS];uint32_t reverse[2][2];uint32_t crc;} ko_play_record_t;
_Static_assert(KO_PLAY_REC_OFF+sizeof(ko_play_record_t)<=4096u,"play points fit existing metadata");
static int ko_play_record_ok(const ko_play_record_t *r){return r->magic==KO_PLAY_MAGIC && r->crc==st_crc32(r,sizeof *r-4);}
#define KO_REC_MAGIC 0x324F4B46u /* FKO2; FKO1 remains readable */
#define KO_REC_OFF 256u
#define KO_SECOND_REC_OFF 1024u
typedef struct {
    uint32_t magic, song_crc, kit_crc;
    ko_disk_table_t table;
    ko_comp_t comp[2];
    uint8_t rsv[2];
    uint32_t crc;
} ko_record_t;
_Static_assert(KO_SECOND_REC_OFF + sizeof(ko_record_t) <= 4096u, "KO metadata sector");
#define KO_KIT_REC_OFF 1792u
typedef struct {uint32_t magic,kit_crc;ko_pad_params_t pad[16];uint32_t crc;} ko_kit_record_t;
_Static_assert(KO_KIT_REC_OFF+sizeof(ko_kit_record_t)<=4096,"kit record fits");
/* Unused space after the drum settings, no changes to the sample bank. */
#define CROW_BUS_OFF 1880u
typedef struct {uint32_t magic;crow_strip_t strip[CROW_BUSES];uint16_t reserved;uint32_t crc;} crow_bus_record_t;
_Static_assert(KO_KIT_REC_OFF+sizeof(ko_kit_record_t)<=CROW_BUS_OFF && CROW_BUS_OFF+sizeof(crow_bus_record_t)<=2048,"bus settings fit");
#define CROW_BUS_MAGIC 0x31535542u
static int crow_valid(const crow_bus_record_t *b){
 if(b->magic!=CROW_BUS_MAGIC || b->crc!=st_crc32(b,sizeof *b-4))return 0;
 for(uint32_t k=0;k<CROW_BUSES;k++){
  const crow_strip_t *s=b->strip+k;
  if(s->pan < -64 || s->pan>64 || (s->level|s->delay|s->chorus|s->reverb)>127)return 0;
 }
 return 1;
}
#define KO_PERF_REC_OFF 2048u
typedef struct {uint32_t magic,song_crc[2],kit_crc;uint8_t quant[3],choke[2],rsv[3];uint32_t crc;} ko_perf_record_t;
_Static_assert(sizeof(ko_perf_record_t)==28u && KO_PERF_REC_OFF+sizeof(ko_perf_record_t)<=4096u,"performance record fits");
#define KO_EXTRA_REC_OFF 2304u
#define KO_EXTRA_MAGIC 0x3258454bu /* KEX2 */
typedef struct {uint32_t magic,song_crc[2];ko_disk_table_t alternate[2];uint8_t layout[2],roll_on,roll_div;uint32_t crc;} ko_extra_record_t;
_Static_assert(KO_EXTRA_REC_OFF+sizeof(ko_extra_record_t)<=4096u,"alternate layouts fit existing metadata");
#define KO_SYNC_REC_OFF 3456u
#define KO_SYNC_MAGIC 0x3159534bu /* KSY1 */
typedef struct {uint32_t magic,song_crc[2];ko_sync_t sync[2];uint32_t crc;} ko_sync_record_t;
_Static_assert(KO_SYNC_REC_OFF+sizeof(ko_sync_record_t)<=4096u,"sync fits existing metadata");
/* Versioned, audio-bound scratch preferences in unused metadata bytes. Runtime
 * voices, cue, motor on/off and fader level are deliberately never restored. */
#define KO_SCRATCH_REC_OFF 3584u
#define KO_SCRATCH_MAGIC 0x31524353u /* SCR1 */
typedef struct {int16_t rate,cents;uint16_t brake_ms,release_ms;uint8_t sensitivity,record;uint8_t rsv[2];} ko_scratch_pref_t;
typedef struct {uint32_t magic,song_crc[2];ko_scratch_pref_t pref[2];uint32_t crc;} ko_scratch_record_t;
_Static_assert(KO_SYNC_REC_OFF+sizeof(ko_sync_record_t)<=KO_SCRATCH_REC_OFF && KO_SCRATCH_REC_OFF+sizeof(ko_scratch_record_t)<=KO_PLAY_REC_OFF,"scratch record has no overlap");
static int ko_scratch_record_ok(const ko_scratch_record_t *r) {
    if(r->magic!=KO_SCRATCH_MAGIC || r->crc!=st_crc32(r,sizeof *r-4))return 0;
    for(uint32_t i=0;i<2;i++){const ko_scratch_pref_t *p=&r->pref[i];if(p->rate<-400 || p->rate>400 || p->cents<-100 || p->cents>100 || p->brake_ms>2000 || p->release_ms>500 || p->sensitivity>7 || p->record>1)return 0;}
    return 1;
}
static int ko_sync_ok(const ko_sync_record_t *r) {
    if(r->magic!=KO_SYNC_MAGIC || r->crc!=st_crc32(r,sizeof *r-4))return 0;
    for(uint32_t i=0;i<2;i++)if(r->sync[i].on>1 || r->sync[i].whole>1 || r->sync[i].beats>64 || r->sync[i].samples>8000000u || (r->sync[i].on && (!r->sync[i].beats || !r->sync[i].samples)))return 0;
    return 1;
}
static int ko_extra_ok(const ko_extra_record_t *r) {return (r->magic==KO_EXTRA_MAGIC || r->magic==0x3158454bu) && r->crc==st_crc32(r,sizeof *r-4u) && r->layout[0]<=1 && r->layout[1]<=1 && r->roll_on<=1 && r->roll_div<=3 && r->alternate[0].n<=KO_CHOPS && r->alternate[1].n<=KO_CHOPS;}
static int ko_perf_record_ok(const ko_perf_record_t *r) {
    if(r->magic!=0x3152504bu || r->crc!=st_crc32(r,sizeof *r-4))return 0;
    for(uint32_t i=0;i<3;i++)if(r->quant[i]>2)return 0;
    return r->choke[0]<=1 && r->choke[1]<=1;
}
static int ko_kit_record_ok(const ko_kit_record_t *r) {
    if(r->magic!=0x3150444bu || r->crc!=st_crc32(r,sizeof *r-4)) return 0;
    for(uint32_t i=0;i<16;i++)if(r->pad[i].pitch<-24 || r->pad[i].pitch>24 || r->pad[i].level>127 || r->pad[i].decay>127 || r->pad[i].choke>4)return 0;
    return 1;
}
static int ko_record_ok(const ko_record_t *r)
{
    return (r->magic == KO_REC_MAGIC || r->magic==0x314F4B46u) && r->crc == st_crc32(r, sizeof *r - 4u);
}
typedef struct {uint32_t magic,kit;cr_cut_t c[16];uint32_t crc;} cut_disk_t;
#define CUT_OFF 3952u
_Static_assert(KO_PLAY_REC_OFF+sizeof(ko_play_record_t)<=CUT_OFF && CUT_OFF+sizeof(cut_disk_t)<=4096,"trim layout");
static const cut_disk_t *cut_old(void){return (const cut_disk_t *)(smp_user_xip(0)+SLC_REC_OFF+CUT_OFF);}
static void cr_seek(int p,uint32_t a,uint32_t b){
    voice_t v;memset(&v,0,sizeof v);
    const smp_zone_t *z=&usr_zone[1][p];
    if(p>=usr_nz[1] || a>=b || b>z->n)a=b=0;
    while(v.ph[0]<a){
        if(!(v.ph[0]&8191))fm1_wdt_feed();
        sample_next(z,&v,0);
    }
    fm1_irq_off();cuts[p]=(cr_cut_t){a,b};cr_pred[p]=v.s[0];cr_idx[p]=v.s[1];fm1_irq_on();
}
static void ko_store_load(void)
{
    if (!slc_rec_room(0)) return;
    const ko_record_t *r = (const ko_record_t *)(smp_user_xip(0) + SLC_REC_OFF + (ko_id()?KO_SECOND_REC_OFF:KO_REC_OFF));
    if(!ko_id()) {const ko_kit_record_t *kit=(const ko_kit_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_KIT_REC_OFF);
        const cut_disk_t *r0=cut_old();
        if(r0->magic==0x31545543 && r0->kit==ko.kit_crc && r0->crc==st_crc32(r0,sizeof *r0-4))
            for(int i=0;i<16;i++)cr_seek(i,r0->c[i].a,r0->c[i].b);
        if(ko_kit_record_ok(kit) && kit->kit_crc==ko.kit_crc) memcpy(ko_kit_params,kit->pad,sizeof ko_kit_params);}
    if(!ko_id()){
        const crow_bus_record_t *b=(const crow_bus_record_t *)(smp_user_xip(0)+SLC_REC_OFF+CROW_BUS_OFF);
        if(crow_valid(b))memcpy(crow_strip,b->strip,sizeof crow_strip);
    }
    const ko_perf_record_t *perf=(const ko_perf_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_PERF_REC_OFF);
    if(ko_perf_record_ok(perf)) {
        if(perf->song_crc[ko_id()]==ko.song_crc) {
            uint8_t w=perf->rsv[ko_id()];
            crow_widths[ko_id()]=(w==6 || w==8 || w==12)?w:0;
            ko_piano_low[ko_id()*2]=crow_widths[ko_id()]?0:60;
            ko_quantize[ko_id()?2:0]=perf->quant[ko_id()?2:0];ko_choke[ko_id()]=perf->choke[ko_id()];}
        if(!ko_id() && perf->kit_crc==ko.kit_crc)ko_quantize[1]=perf->quant[1];
    }
    const ko_extra_record_t *extra=(const ko_extra_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_EXTRA_REC_OFF);
    if(ko_extra_ok(extra)) {
        if(extra->song_crc[ko_id()]==ko.song_crc) {ko_disk_decode(&ko_alternate[ko_id()],&extra->alternate[ko_id()]);ko_layout[ko_id()]=extra->layout[ko_id()];if(extra->magic==0x3158454bu)for(uint32_t j=0;j<KO_CHOPS;j++){ko_alternate[ko_id()].chop[j].bus=0;ko_alternate[ko_id()].chop[j].rate_id=0;ko_alternate[ko_id()].chop[j].cents=0;ko_alternate[ko_id()].chop[j].gain=ko_alternate[ko_id()].chop[j].xfade=0;}}
        if(!ko_id()){ko_roll_enabled=extra->roll_on;ko_roll_div=extra->roll_div;}
    }
    const ko_sync_record_t *sync=(const ko_sync_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_SYNC_REC_OFF);
    if(ko_sync_ok(sync) && sync->song_crc[ko_id()]==ko.song_crc)ko_sync[ko_id()]=sync->sync[ko_id()];
    const ko_scratch_record_t *scratch=(const ko_scratch_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_SCRATCH_REC_OFF);
    if(ko_scratch_record_ok(scratch) && scratch->song_crc[ko_id()]==ko.song_crc){
        const ko_scratch_pref_t *p=&scratch->pref[ko_id()];uint32_t id=ko_id();
        ko_scratch[id].rate=p->rate;ko_scratch_tune(id,p->cents);ko_scratch[id].brake_ms=p->brake_ms;ko_scratch[id].release_ms=p->release_ms;ko_scratch[id].sensitivity=p->sensitivity;ko_scratch[id].record=p->record;
    }
#if FELUCCA_KO_MAINT
    if(ko_bank_active && (!ko_record_ok(r) || r->song_crc!=ko.song_crc)){
        uint32_t avail;const ko_keep_record_t *saved=(const ko_keep_record_t *)KO_BANK_XIP(ko_bank_phys(KO_KEEP_OFFSET,&avail));
        if(saved->magic==KO_KEEP_MAGIC && saved->slot==ko_id() && saved->song_crc==ko.song_crc && saved->crc==st_crc32(saved,sizeof *saved-4)){ko_restore(&saved->table);ko_alternate[ko_id()]=saved->table;}
    }
#endif
    if (!ko_record_ok(r)) return;
    if (r->song_crc == ko.song_crc) {
        ko_table_t table;ko_disk_decode(&table,&r->table);
        if(r->magic==0x314F4B46u)for(uint32_t j=0;j<KO_CHOPS;j++){table.chop[j].bus=0;table.chop[j].rate_id=0;table.chop[j].cents=0;table.chop[j].gain=table.chop[j].xfade=0;}
        const ko_play_record_t *play=(const ko_play_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_PLAY_REC_OFF);
        if(ko_play_record_ok(play) && play->song_crc[ko_id()]==ko.song_crc) {
            for(uint32_t j=0;j<KO_CHOPS;j++) {table.chop[j].play=play->point[ko_id()][0][j];table.chop[j].reverse=(play->reverse[ko_id()][0]>>j)&1u;ko_alternate[ko_id()].chop[j].play=play->point[ko_id()][1][j];ko_alternate[ko_id()].chop[j].reverse=(play->reverse[ko_id()][1]>>j)&1u;}
        }
        (void)ko_restore(&table);
        if(r->rsv[0]<=1) ko_seq[ko_id()?2:0].end_mode=r->rsv[0];
        if (ko_comp_valid(&r->comp[0])) ko.comp[0] = r->comp[0];
    }
    if (r->kit_crc == ko.kit_crc && ko_comp_valid(&r->comp[1])) {ko.comp[1] = r->comp[1];if(!ko_id() && r->rsv[1]<=1) ko_seq[1].end_mode=r->rsv[1];}
}
/* Also called for ordinary SLM1 edits: preserve KO bytes through the shared-sector erase. */
/* Previous 2-bit records are decoded in place until the first metadata save.
 * Two 104-byte records fit after each 544-byte sampler record. */
typedef struct { uint16_t magic;uint8_t len,bpm,bits[64];uint32_t crc;} cs_old_t;
typedef struct { uint16_t magic;uint8_t len,bpm,bits[64],high[32];uint32_t crc;} cs_disk_t;
#define CS_OFFSET(k) (800u+768u*((k)/2u)+104u*((k)%2u))
_Static_assert(sizeof(cs_disk_t)==104 && sizeof(cs_old_t)==72 &&
 KO_REC_OFF+sizeof(ko_record_t)<=800 && CS_OFFSET(1)+104<=KO_SECOND_REC_OFF &&
 KO_SECOND_REC_OFF+sizeof(ko_record_t)<=1568 && CS_OFFSET(3)+104<=KO_KIT_REC_OFF,"song metadata gaps");
static cs_disk_t cs_copy[4] __attribute__((section(".pool")));
static const cs_disk_t *cs_read(uint32_t k){
    const uint8_t *base=smp_user_xip(0)+SLC_REC_OFF;
    const cs_disk_t *r=(const cs_disk_t *)(base+CS_OFFSET(k));
    if(r->magic==0x5344)return r;
    const cs_old_t *old=(const cs_old_t *)(base+(k?2080u+72u*(k-1u):1936u));
    cs_disk_t *d=&cs_copy[k];
    memset(d,0,sizeof *d);
    if(old->magic==0x5343 && old->crc==st_crc32(old,sizeof *old-4)){
        memcpy(d,old,sizeof *old-4);d->magic=0x5344;d->crc=st_crc32(d,sizeof *d-4);
    }
    return d;
}
static int ko_store_sector(int update)
{
    slc_rec_t slices;
    ko_record_t records[1+FELUCCA_KO_DUAL];
    uint32_t off=SMP_USER_BASE+SLC_REC_OFF, context=ko_context, changed=0;
    if (!slc_rec_room(0)) return 1;
    slc_rec_make(0,&slices);memset(records,0,sizeof records);
    changed=memcmp(&slices,smp_user_xip(0)+SLC_REC_OFF,sizeof slices)!=0;
    for (uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++) {
        ko_context=i;
        ko_record_t *r=&records[i];
        uint32_t at=i?KO_SECOND_REC_OFF:KO_REC_OFF;
        const ko_record_t *old=(const ko_record_t *)(smp_user_xip(0)+SLC_REC_OFF+at);
        if (update) {
            r->magic=KO_REC_MAGIC;r->song_crc=ko.song_crc;r->kit_crc=ko.kit_crc;
            ko_disk_encode(&r->table,ko_table());

            r->comp[0]=ko.comp[0];r->comp[1]=ko.comp[1];r->rsv[0]=ko_seq[i?2:0].end_mode;r->rsv[1]=i?0:ko_seq[1].end_mode;r->crc=st_crc32(r,sizeof *r-4u);
        } else if (ko_record_ok(old)) *r=*old;
        changed |= r->magic && memcmp(r,old,sizeof *r);
    }
    ko_context=context;
    ko_kit_record_t kit;memset(&kit,0,sizeof kit);
    const ko_kit_record_t *oldkit=(const ko_kit_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_KIT_REC_OFF);
    if(update) {kit.magic=0x3150444bu;kit.kit_crc=ko_states[0].kit_crc;memcpy(kit.pad,ko_kit_params,sizeof kit.pad);kit.crc=st_crc32(&kit,sizeof kit-4);}
    else if(ko_kit_record_ok(oldkit)) kit=*oldkit;
    changed|=kit.magic && memcmp(&kit,oldkit,sizeof kit);
    const crow_bus_record_t *oldbus=(const crow_bus_record_t *)(smp_user_xip(0)+SLC_REC_OFF+CROW_BUS_OFF);
    crow_bus_record_t bus={0};
    if(update){
        bus.magic=CROW_BUS_MAGIC;memcpy(bus.strip,crow_strip,sizeof crow_strip);
        bus.crc=st_crc32(&bus,sizeof bus-4);
    }else if(crow_valid(oldbus))bus=*oldbus;
    changed|=bus.magic && memcmp(&bus,oldbus,sizeof bus);
    ko_perf_record_t perf;memset(&perf,0,sizeof perf);
    const ko_perf_record_t *oldperf=(const ko_perf_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_PERF_REC_OFF);
    if(update) {perf.magic=0x3152504bu;perf.song_crc[0]=ko_states[0].song_crc;
        if(FELUCCA_KO_DUAL)perf.song_crc[1]=ko_states[1].song_crc;
        perf.rsv[0]=crow_widths[0];perf.rsv[1]=crow_widths[1];perf.kit_crc=ko_states[0].kit_crc;memcpy(perf.quant,ko_quantize,sizeof ko_quantize);memcpy(perf.choke,ko_choke,sizeof ko_choke);perf.crc=st_crc32(&perf,sizeof perf-4);}
    else if(ko_perf_record_ok(oldperf))perf=*oldperf;
    changed|=perf.magic && memcmp(&perf,oldperf,sizeof perf);
    ko_extra_record_t extra;memset(&extra,0,sizeof extra);
    const ko_extra_record_t *oldextra=(const ko_extra_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_EXTRA_REC_OFF);
    if(update) {extra.magic=KO_EXTRA_MAGIC;for(uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++){extra.song_crc[i]=ko_states[i].song_crc;ko_disk_encode(&extra.alternate[i],&ko_alternate[i]);extra.layout[i]=ko_layout[i];}extra.roll_on=ko_roll_enabled;extra.roll_div=ko_roll_div;extra.crc=st_crc32(&extra,sizeof extra-4u);}
    else if(ko_extra_ok(oldextra))extra=*oldextra;
    changed|=extra.magic && memcmp(&extra,oldextra,sizeof extra);
    ko_sync_record_t sync;memset(&sync,0,sizeof sync);
    const ko_sync_record_t *oldsync=(const ko_sync_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_SYNC_REC_OFF);
    if(update){sync.magic=KO_SYNC_MAGIC;for(uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++){sync.song_crc[i]=ko_states[i].song_crc;sync.sync[i]=ko_sync[i];}sync.crc=st_crc32(&sync,sizeof sync-4);}
    else if(ko_sync_ok(oldsync))sync=*oldsync;
    changed|=sync.magic && memcmp(&sync,oldsync,sizeof sync);
    ko_scratch_record_t scratch;memset(&scratch,0,sizeof scratch);
    const ko_scratch_record_t *oldscratch=(const ko_scratch_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_SCRATCH_REC_OFF);
    if(update){scratch.magic=KO_SCRATCH_MAGIC;for(uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++){
        scratch.song_crc[i]=ko_states[i].song_crc;scratch.pref[i]=(ko_scratch_pref_t){.rate=ko_scratch[i].rate,.cents=ko_scratch[i].cents,.brake_ms=ko_scratch[i].brake_ms,.release_ms=ko_scratch[i].release_ms,.sensitivity=ko_scratch[i].sensitivity,.record=ko_scratch[i].record};
    }scratch.crc=st_crc32(&scratch,sizeof scratch-4);}
    else if(ko_scratch_record_ok(oldscratch))scratch=*oldscratch;
    changed|=scratch.magic && memcmp(&scratch,oldscratch,sizeof scratch);
    ko_play_record_t play;memset(&play,0,sizeof play);
    const ko_play_record_t *oldplay=(const ko_play_record_t *)(smp_user_xip(0)+SLC_REC_OFF+KO_PLAY_REC_OFF);
    if(update){play.magic=KO_PLAY_MAGIC;for(uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++){
        play.song_crc[i]=ko_states[i].song_crc;
        for(uint32_t j=0;j<KO_CHOPS;j++){play.point[i][0][j]=ko_states[i].table[ko_states[i].current].chop[j].play;play.point[i][1][j]=ko_alternate[i].chop[j].play;play.reverse[i][0]|=(uint32_t)ko_states[i].table[ko_states[i].current].chop[j].reverse<<j;play.reverse[i][1]|=(uint32_t)ko_alternate[i].chop[j].reverse<<j;}
    }play.crc=st_crc32(&play,sizeof play-4);}
    else if(ko_play_record_ok(oldplay))play=*oldplay;
    changed|=play.magic && memcmp(&play,oldplay,sizeof play);
    cut_disk_t trim=*cut_old();
    if(update){
        trim.magic=0x31545543;trim.kit=ko_states[0].kit_crc;memcpy(trim.c,cuts,sizeof cuts);
        trim.crc=st_crc32(&trim,sizeof trim-4);
        changed|=memcmp(&trim,cut_old(),sizeof trim)!=0;
    }
    if(!changed && update!=2)return 0;
    for(uint32_t k=0;k<4;k++){
        cs_disk_t *r=&cs_copy[k];
        if(update==2 && k==cs.slot){
            memset(r,0,sizeof *r);r->magic=0x5344;r->len=cs.len;r->bpm=song.g[G_BPM];
            for(uint32_t j=0;j<cs.len;j++){r->bits[j/4]|=(cs.data[j]&3u)<<((j%4)*2);r->high[j/8]|=(cs.data[j]>>2)<<(j%8);}
            r->crc=st_crc32(r,sizeof *r-4);
        }else *r=*cs_read(k);
    }
    if (st_erase(off) || st_prog(off,&slices,sizeof slices)) return 2;
    for (uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++)
        if (records[i].magic && st_prog(off+(i?KO_SECOND_REC_OFF:KO_REC_OFF),&records[i],sizeof records[i])) return 2;
    for(uint32_t k=0;k<4;k++)if(cs_copy[k].magic==0x5344 && st_prog(off+CS_OFFSET(k),&cs_copy[k],sizeof(cs_disk_t)))return 2;
    if(kit.magic && st_prog(off+KO_KIT_REC_OFF,&kit,sizeof kit))return 2;
    if(bus.magic && st_prog(off+CROW_BUS_OFF,&bus,sizeof bus))return 2;
    if(perf.magic && st_prog(off+KO_PERF_REC_OFF,&perf,sizeof perf))return 2;
    if(extra.magic && st_prog(off+KO_EXTRA_REC_OFF,&extra,sizeof extra))return 2;
    if(sync.magic && st_prog(off+KO_SYNC_REC_OFF,&sync,sizeof sync))return 2;
    if(scratch.magic && st_prog(off+KO_SCRATCH_REC_OFF,&scratch,sizeof scratch))return 2;
    if(trim.magic==0x31545543 && st_prog(off+CUT_OFF,&trim,sizeof trim))return 2;
    if(play.magic && st_prog(off+KO_PLAY_REC_OFF,&play,sizeof play))return 2;
    return 3;
}
static int cs_storage(int save){
    if(!slc_rec_room(0))return 0;
    if(save && (!flash_ok || ko_store_sector(2)!=3))return 0;
    const cs_disk_t *r=save?(const cs_disk_t *)(smp_user_xip(0)+SLC_REC_OFF+CS_OFFSET(cs.slot)):cs_read(cs.slot);
    if(r->magic!=0x5344 || r->len>CS_MAX || r->bpm<40 || r->bpm>240 || r->crc!=st_crc32(r,sizeof *r-4))return 0;
    if(save)return !memcmp(r,&cs_copy[cs.slot],sizeof *r);
    for(uint32_t i=0;i<r->len;i++)cs.data[i]=((r->bits[i/4]>>((i%4)*2))&3)|(((r->high[i/8]>>(i%8))&1)<<2);
    cs.len=r->len;if(!CROW_EXTERNAL)song.g[G_BPM]=r->bpm;
    return 1;
}
static void ko_store_poll(void)
{
    ko_blend_poll();
    static uint32_t seen, at;
    uint32_t revision=ko_states[0].revision, dirty=ko_states[0].dirty;
    if (FELUCCA_KO_DUAL) { revision+=ko_states[1].revision;dirty|=ko_states[1].dirty; }
    if (seen != revision) { seen = revision; at = fm1_ms; }
    if (!dirty || !flash_ok || transport_busy() || voices_busy() || fm1_ms - at < 1000u) return;
    int rc = ko_store_sector(1);
    if (rc == 2) { at = fm1_ms; ui_message("KO SAVE ERROR"); return; } /* retry */
    for (uint32_t i=0;i<1u+FELUCCA_KO_DUAL;i++) ko_states[i].dirty=0;
    ui_message(rc == 1 ? "KO EDITS NOT SAVED" : "KO SAVED");
}
