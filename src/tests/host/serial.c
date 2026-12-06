/* HOST TEST ONLY: serial port replaced by stdin/stdout */
#include "serial.h"
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(n),"b"(a),"c"(b),"d"(c):"memory");return r;}
void host_exit(int code);
static int peeked = -1;
void serial_init(void){}
void serial_putc(char c){ sys(4,1,(int)&c,1); }
void serial_puts(const char* s){ int n=0; while(s[n]) n++; sys(4,1,(int)s,n); }
int serial_haschar(void){
    if (peeked >= 0) return 1;
    struct { int fd; short ev, rev; } p = { 0, 1, 0 };
    if (sys(168,(int)&p,1,0) > 0) {
        char c; int r = sys(3,0,(int)&c,1);
        if (r <= 0) { serial_puts("\n[host] stdin closed, exiting\n"); host_exit(0); }
        peeked = (unsigned char)c; return 1;
    }
    return 0;
}
char serial_getc(void){ while(!serial_haschar()); char c=(char)peeked; peeked=-1; return c; }
