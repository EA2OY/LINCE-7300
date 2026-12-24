/* SPDX-License-Identifier: GPL-3.0-only
 * La transmision de la app (mods/ft8/src/tx.c, tal cual) con una radio de mentira: test_ft8_onda MODO TEXTO salida.s16 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ic705.h"
#include "ft8_shared.h"

uint32_t now_; struct ft8_cfg ft8_cfg;
void *ic_alloc(uint32_t n){return calloc(1,n);} 
uint32_t ft8_rx_samples(void){return now_;}
void *ft8_hash_if(void){return 0;}
void ic_log(const char*s){} void ic_log_u32(const char*s,uint32_t v){}
int ic_file_open(const char*p,int w){return w?3:-5;} int ic_file_read(int h,void*b,uint32_t n){return 0;} int ic_file_write(int h,const void*b,uint32_t n){return n;}
int ic_file_close(int h){return 0;} int ic_file_delete(const char*p){return 0;} void ic_sleep_ms(uint32_t m){}
int ic_voice_tx_rescan(void){return 1;} int ic_voice_tx_memory(uint32_t c){return 0;}
int ic_tx_request(const struct ic_tx_req*r){return 1;} int ic_tx_state_of(int h){return IC_TX_ON;} void ic_tx_end(int h){} void ic_tx_channel_busy(int b){}
void ft8_qso_sent(void){} void ft8_qso_stop(void){} int ft8_slot_done(void){return 1;}
void on_tx(int16_t *s);
int main(int c,char**v){
  int m=atoi(v[1]); ft8_cfg.tx_hz=1500;
  ft8_tx_prepare(); ft8_tx_set_mode(m); ft8_tx_launch(1);
  if(!ft8_tx_queue(v[2],0)) return 2;
  ft8_tx_slot(0,0); ft8_tx_tick();
  FILE*f=fopen(v[3],"wb"); int n=(m==0?13:m==1?6:3)*8000+4000;
  for(;now_<n;now_+=6){int16_t s[6]={0};on_tx(s);fwrite(s,2,6,f);} fclose(f); return 0;}
