/* QATSI 0.4.1. GPL-3.0-or-later with OP-1 permission.
   Sequencer ABI and player layout adapted from Hundekraft c64arp / peal. */
#include "op1_feature_seq.h"
#include "op1_synth.h"
#include "op1_keyvel.h"
#include "impact.h"

#define MODE() (*(volatile int *)0x01DE4C40==1)
static int cm_on(int pitch,int key,int velocity){return op1_seq_note_on_quantized(0,pitch,key,velocity);}
static void cm_off(int id){op1_seq_note_off(id);}
#include "engine.h"
#include "screen.h"
static int down(void *p,int k){
 uint32_t caller=OP1_SEQ_CALLER();(void)p;
 if(MODE()||(unsigned)k>=24)return 0;
 int slot=*(volatile int *)0xFF8016D4&7;
 int oct=((const int *)0x01DFE4E0)[slot];
 if(bypass)return 0;
 int v=readImpact(k,OP1_SEQ_MIDI_CALLER(caller),op1_key_velocity.fn);
 return strikeKey(k,op1_seq_key_note(0,k,oct,caller),v);
}
static int up(void *p,int k){(void)p;noteUp(k);return 1;}
static int nop(void *p){(void)p;return 0;}
static void reset(void *p){(void)p;panic();}
static void tick(void *p,int counter){(void)p;(void)counter;advance();}
static const uint32_t vt[16]={0,0,0,(uint32_t)nop,0,(uint32_t)down,0,(uint32_t)up,0,(uint32_t)reset,0,(uint32_t)tick,0,(uint32_t)nop,0,(uint32_t)reset};
static struct {const uint32_t *vt;uint32_t pad[7];} player={vt,{0}};
static void *get_player(void){return &player;}
static int input(const op1_input *in){
 if(in->type==OP1_IN_KEY&&in->code==0x23&&in->pressed)panic();
 return 0;
}
static int key(int mode,int code,int pressed,int shift){
 (void)mode;(void)pressed;(void)shift;return code>=10&&code<=12;
}
static void init(void *s){(void)s;}
static void update(void *s,int dt){(void)dt;display(s,op1_raster(),MODE());}
const op1_screen_t SCREEN_qatsi={init,update};
static const op1_seq_type_t type={.name="qatsi",.player=get_player,.svg="qatsi.svg",.screen=&SCREEN_qatsi,.key=key,.press=press,.turn=turn,.midi_start=panic};
const op1_feature_t FEATURE_qatsi={.api=OP1_FEATURE_API,.priority=1000,.name="qatsi",.seq=&type,.input=input};
