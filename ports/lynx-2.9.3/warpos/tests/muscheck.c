#include "m68k.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
unsigned char mem[0x800000];
unsigned m68k_read_memory_8(unsigned a){assert(a<sizeof(mem));return mem[a];}
unsigned m68k_read_memory_16(unsigned a){return m68k_read_memory_8(a)*256+m68k_read_memory_8(a+1);}
unsigned m68k_read_memory_32(unsigned a){return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){assert(a<sizeof(mem));mem[a]=v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
#define W m68k_write_memory_32
#define R m68k_read_memory_32
#define REG(k) m68k_get_reg(NULL,M68K_REG_##k)
int main(void){
 const char *args="-dump TestDisplay.html\n";
 assert(fread(mem+0x100000,1,0x274,stdin)==0x274);
 W(0,0x7f0000); W(4,0x100000); W(0x7f0000,0x20000);
 m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68040);m68k_pulse_reset();
 W(4,0x50000);W(0x60000+172,0x65000>>2);W(0x65010,0x68000>>2);
 mem[0x68000]=8;strcpy((char*)mem+0x68001,"ALynxPPC");
 strcpy((char*)mem+0x70000,args);
 m68k_set_reg(M68K_REG_A0,0x70000);m68k_set_reg(M68K_REG_D0,strlen(args));
 for(int i=0;i<10000;i++){
  unsigned pc=REG(PC),v=0;
  if(pc==0x20000){assert(REG(D0)==12);puts("Musashi 68040 startup, argv, RunPPC stub and return OK");return 0;}
  if(pc>=0x100000){m68k_execute(1);continue;}
  switch(pc){
   case 0x50000-294:v=0x60000;break;
   case 0x50000-552:v=mem[REG(A1)]=='d'?0x54000:0x38000;break;
   case 0x50000-414:case 0x38000-60:break;
   case 0x38000-54:v=0x71000;break;
   case 0x54000-54:v=1;break;
   case 0x54000-60:v=2;break;
   case 0x38000-30:{
    unsigned pp=REG(A0),argv=R(pp+24);
    assert(R(pp)==0x101020 && R(pp+20)==3);
    assert(!strcmp((char*)mem+R(argv+4),"-dump"));
    assert(!strcmp((char*)mem+R(argv+8),"TestDisplay.html"));
    W(pp+20,12);break;}
   default:fprintf(stderr,"PC %x\n",pc);return 1;
  }
  m68k_set_reg(M68K_REG_D0,v);m68k_write_memory_16(pc,0x4e75);m68k_execute(1);
 }
 return 1;
}
