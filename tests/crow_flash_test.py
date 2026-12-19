# SPDX-License-Identifier: GPL-3.0-only
"""Use the hardware project save/fetch and single decode window with a host NOR."""
from pathlib import Path
import subprocess
def read(n):return Path(n).read_text()
project=read('firmware/src/project.c')
# Enable flash for the project window, fetch, save and lookup. Leave HAL boot disabled.
for marker in ('#if FELUCCA_FLASH\n#define CP_WINDOW','#if FELUCCA_FLASH\n/* slot from flash','#if FELUCCA_FLASH\n    if (flash_ok) {\n        if (st_save(CP_OBJ','#if FELUCCA_SAMPLER_ONLY && FELUCCA_FLASH\n    if(slot>=4)'):
 assert marker in project,marker
 project=project.replace(marker,marker.replace('FELUCCA_FLASH','1'))
ui=read('tests/ui_test.c')
ko=read('tests/ko_test.c')
hooks=ko[ko.index('#define ko_flash'):ko.index('#include "../firmware/src/slice_store.c"')]
hooks=hooks.replace('static uint8_t flash_ok','static uint8_t nor[0x100000];\nstatic uint8_t flash_ok')
hooks=hooks.replace('off < SMP_USER_BASE || off - SMP_USER_BASE + n > sizeof ko_flash','off+n>sizeof nor').replace('off < SMP_USER_BASE || off - SMP_USER_BASE + 4096u > sizeof ko_flash','off+4096u>sizeof nor').replace('(uint8_t *)ko_flash + off - SMP_USER_BASE','(off>=SMP_USER_BASE?(uint8_t *)ko_flash+off-SMP_USER_BASE:nor+off)')
ui=ui.replace('#include "../firmware/src/project.c"',hooks+'\n'+project)
ko=ko[:ko.index('#include "ui_test.c"')]+ui+'\n'+ko[ko.index('#include "../firmware/src/slice_store.c"'):]
test=read('tests/crow_song_test.c').replace('#include "ko_test.c"',ko)
test=test.replace('ko_pattern_sel=0;press(B_SCL);press(B_SCL);','''
 bad+=check("all eight saved",ko_pattern_mask==255 && sizeof crow_upper==3840);
 for(unsigned i=0;i<8;i++){
    if(i<4){memset(&CP_SLOT(i),0,sizeof(project_store_t));proj_fetch(i);}
    bad+=check("reload independent slot",project_used(i) && proj_scratch.t[1].step[0].note[0]==60+i);
 }
 unsigned keys[]={0,2,4,6,7,9,11,12};
 ko_pattern_sel=0;press(B_SCL);
 for(int i=0;i<8;i++){
    ko_pattern_keys(1u<<keys[i]);ko_pattern_keys(1u<<keys[i]);
    bad+=check("physical pattern key",ko_pattern_sel==i && trk[1].step[0].note[0]==60+i);
 }
 for(unsigned i=4;i<8;i++){
    uint32_t avail;for(unsigned j=0;j<2;j++)
      bad+=check("only reserved sectors",st_sector(CP_OBJ(i),j)==ko_bank_phys(CROW_LIMIT+4096*(2*(i-4)+j),&avail));
    trk[1].step[0].note[0]=70+i;bad+=check("second commit",!project_save(i));
    torn=1;bad+=check("interrupted save rolls back",project_save(i)!=0 && project_used(i) && proj_scratch.t[1].step[0].note[0]==70+i);torn=0;
 }
 unsigned count=erases;crow_capacity=KO_BANK_CAPACITY;
 bad+=check("legacy overlap blocks erase",project_save(7)!=0 && erases==count && !project_used(7));
 crow_capacity=CROW_LIMIT;
 ko_pattern_sel=0;press(B_SCL);
 cs_old_t prior={.magic=0x5343,.len=4,.bpm=125,.bits={0xe4}};
 prior.crc=st_crc32(&prior,sizeof prior-4);
 memcpy((uint8_t*)ko_flash+SLC_REC_OFF+1936,&prior,sizeof prior);
 cs_load(0);bad+=check("legacy A-D decoded",cs.len==4 && !memcmp(cs.data,"\\0\\1\\2\\3",4));
 ko_store_sector(2);cs_load(0);bad+=check("auto migration",cs.len==4 && cs.data[3]==3);
 cs.compose=1;cs.pos=0;cs.len=0;for(int i=0;i<8;i++)cs_edit(0,i);
 cs_button(B_SAVE);cs_load(0);press(B_PLAY);events_block(CTL);
 for(unsigned i=0;i<8;i++){
    bad+=check("all cached sources in order",chain.running && cs.pos==i && chain.lane[1]==i && seq_steps(trk+1)[0].note[0]==(i<4?60:70)+i);
    for(int j=0;j<4;j++){uint32_t d=div_samples(2);chain_tick(d);for(int k=0;k<3;k++)seq_tick(trk+k,d);}
 }
 bad+=check("stops after 8",!song.playing);
 return bad!=0;
''')
Path('build/flash_test.c').write_text(test)
subprocess.run('gcc -O1 -w -DFELUCCA_SAMPLER_ONLY=1 -DFELUCCA_KO_DUAL=1 -Ibuild/gen -Itests -Ifirmware/src build/flash_test.c -lm -o build/flash_test'.split(),check=True)
subprocess.run(['build/flash_test'],check=True)
